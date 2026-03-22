#pragma once
#include <iostream>
#include <vector>
#include <thread>  //C++封装的线程库
#include <time.h>
#include <assert.h>
#include <mutex>
#include <unordered_map>
#include <atomic>
using std::cout;
using std::endl;

#ifdef _WIN32
#include <windows.h>
#else
	//
#endif

//256k
static const size_t MAX_BYTES = 256 * 1024;
static const size_t PAGE_SHIFT = 13;
static const size_t NFREELIST = 208;
// ???为什么是129,不应该是128吗
static const size_t NPAGES = 129;
#ifdef _WIN64
typedef unsigned long long PAGE_ID;
#elif _WIN32
typedef size_t PAGE_ID;
#else
// linux
#endif

//在堆上面申请空间
inline static void* SystemAlloc(size_t kpage)
{
#ifdef _WIN32
	//第一个参数表示起始地址，0表示由系统决定
	//第二个参数是分配的大小，每页8k
	//分配的标志是MEM_COMMIT | MEM_RESERVE，表示同时提交和保留内存
	//权限为PAGE_READWRITE，即可读写。
	void* ptr = VirtualAlloc(0, kpage << 13, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
	//linux下的brk
#endif
	if (ptr == nullptr)
		throw std::bad_alloc();
	return ptr;
}

//
inline static void SystemFree(void* ptr)
{
#ifdef _WIN32
	VirtualFree(ptr, 0, MEM_RELEASE);
#else
	//
#endif
}

//引用是必要的！
inline void*& NextObj(void* obj)
{
	return *(void**)obj;
}

class FreeList
{
public:
	void Push(void* obj)
	{
		assert(obj);
		NextObj(obj) = _freeList;
		_freeList = obj;
		++_size;
	}
	void* Pop()
	{
		assert(_freeList);
		void* obj = _freeList;
		_freeList = NextObj(obj);
		//?first probelm
		_size--;
		return obj;
	}
	//判断数组中的一个元素（对象）是否为空
	bool Empty()
	{
		return _freeList == nullptr;
	}
	size_t& MaxSize()
	{
		return _maxSize;
	}
	//
	void PushRange(void* start, void* end, size_t n)
	{
		//类似于头插
		NextObj(end) = _freeList;
		_freeList = start;
		_size += n;
	}
	//
	void PopRange(void*& start, void*& end, size_t n)
	{
		assert(n <= _size);
		start = _freeList;
		end = start;
		for (size_t i = 0; i < n - 1; i++)
		{
			//problem:应该有size个内存段，但是没有，导致空指针访问
			//reason:在两个函数操作内没有及时更新_size
			if (end == nullptr)
			{
				int x;
			}
			end = NextObj(end);
		}
		_freeList = NextObj(end);
		NextObj(end) = nullptr;
		_size -= n;
	}
	size_t Size()
	{
		//调试中观察
		return _size;
	}
private:
	void* _freeList = nullptr;
	//
	size_t _maxSize = 1;
	size_t _size = 0;
};

//映射规则
class SizeClass
{
public:
	// 整体控制在最多10%左右的内碎片浪费
	// [1,128]					8byte对齐	    freelist[0,16)
	// [128+1,1024]				16byte对齐	    freelist[16,72)
	// [1024+1,8*1024]			128byte对齐	    freelist[72,128)
	// [8*1024+1,64*1024]		1024byte对齐     freelist[128,184)
	// [64*1024+1,256*1024]		8*1024byte对齐   freelist[184,208)
	//变量或函数在程序生命周期内持续存在
	//建议编译器将函数体直接展开到调用处，避免函数调用开销（如栈帧创建、跳转指令）。
	static inline size_t _RoundUp(size_t bytes, size_t alignNum)
	{
		//该函数将给定的字节数bytes向上对齐到alignNum的整数倍
		//    
		return ((bytes + alignNum - 1) & ~(alignNum - 1));
	}
	//
	static inline size_t RoundUp(size_t size)
	{
		if (size <= 128)
		{
			return _RoundUp(size, 8);
		}
		else if (size <= 1024)
		{
			return _RoundUp(size, 16); //具体的实例
		}
		else if (size <= 8 * 1024)
		{
			return _RoundUp(size, 128);
		}
		else if (size <= 64 * 1024)
		{
			return _RoundUp(size, 1024);
		}
		else if (size <= 256 * 1024)
		{
			return _RoundUp(size, 8 * 1024);
		}
		else
		{
			//即2^13=8192字节对齐。和上面是一样的
			// 巨型请求：对齐到系统页（PAGE_SHIFT=13 → 8KB）
			return _RoundUp(size, 1 << PAGE_SHIFT);
		}
	}
	//                                    //align_shift 应该是 3，因为 2^3=8
	static inline size_t _Index(size_t bytes, size_t align_shift)
	{
		//其本质是向上取整到对齐单元的整数倍，再转换为从0开始的连续索引。
		return ((bytes + (1 << align_shift) - 1) >> align_shift) - 1;
	}

	static inline size_t Index(size_t bytes)
	{
		assert(bytes <= MAX_BYTES);
		static int group_array[4] = { 16,56,56,56 };
		if (bytes <= 128)
		{
			return _Index(bytes, 3);
		}
		else if (bytes <= 1024)
		{
			//根据例子
			//
			return _Index(bytes - 128, 4) + group_array[0];
		}
		else if (bytes <= 8 * 1024)
		{
			//
			return _Index(bytes - 1024, 7) + group_array[1]+group_array[0];
		}
		else if (bytes <= 64 * 1024)
		{
			return _Index(bytes - 8 * 1024, 10) + group_array[0] + group_array[1] + group_array[2];
		}
		else if (bytes <= 256 * 1024)
		{
			//第五个区间的桶数量由_Index的结果范围决定。
			return _Index(bytes-64*1024,13)+ group_array[3] + group_array[2] + group_array[1] + group_array[0];
		}
		else {
			assert(false);
		}
		return -1; //错误
	}

	//一次thread cahce 从中心缓存获取多少个
	static size_t NumMoveSize(size_t size)
	{
		assert(size > 0);
		//小的给多点，大的给小点
		int num = MAX_BYTES / size;
		if (num < 2)
			num = 2;
		if (num > 512)
			num = 512;
		return num;
		
	}

	//一次向系统获取几个页
	static size_t NumMovePage(size_t size)
	{
		//先计算向central cache获取多少个
		size_t num = NumMoveSize(size);
		//再计算central cache应向page cache获取的页数
		//计算总字节数
		size_t npage = num * size;
		npage >>= PAGE_SHIFT;  //除以8k
		if (npage == 0)
			npage = 1;
		return npage;
	}

};

//管理多个连续页大块内存跨度结构
struct Span
{
	//还是来讲对于页的理解不够
	PAGE_ID _pageId = 0;  //大块内存起始页的页号
	size_t _n = 0;  //页的数量

	Span* _next = nullptr;
	Span* _prev = nullptr;

	//切好的小对象的大小
	size_t _objSize = 0;
	//切好小块内存，被分配给thread cache的计数
	size_t _useCount = 0;
	//切好的小块内存的自由链表'
	void* _freeList = nullptr;

	bool _isUse = false;
};


//带头双向循环链表
class SpanList
{
public:
	SpanList()
	{
		_head = new Span;
		_head->_next = _head;
		_head->_prev = _head;
	}
	//返回第一个结点（不是头结点！！！）
	Span* Begin()
	{
		return _head->_next;
	}
	Span* End()
	{
		//????为什么是这个？？？
		return _head;
	}
	//在pos位置插入一个Span对象
	void Insert(Span* pos, Span* newSpan)
	{
		//神威难藏泪，入目皆是琳
		assert(pos);
		assert(newSpan);
		Span* prev = pos->_prev;
		//prev pos newSpan
		prev->_next = newSpan;
		newSpan->_prev = prev;
		newSpan->_next = pos;
		pos->_prev = newSpan;  
	}
	//删除pos节点
	void Erase(Span* pos)
	{
		assert(pos);
		assert(pos != _head);
		Span* prev = pos->_prev;
		Span* next = pos->_next;
		prev->_next = next;
		next->_prev = prev;
	}
	//
	bool Empty()
	{
		return _head->_next == _head;
	}
	Span* PopFront()
	{
		Span* front = _head->_next;
		//双向链表
		Erase(front);
		return front;
	}
	void PushFront(Span* span)
	{
		Insert(Begin(), span);
	}
private:
	Span* _head;
public:
	std::mutex _mtx;  //桶锁，锁一行
};