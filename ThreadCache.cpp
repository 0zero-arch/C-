#include "ThreadCache.h"
#include "CentralCache.h"

void* ThreadCache::FetchFromCentralCache(size_t index, size_t size)
{
	//_freeLists[index].MaxSize()的初始值为1
	//SizeClass::NumMoveSize(size)是一次向central cache拿多少个
	
	size_t batchNum = min(_freeLists[index].MaxSize(), SizeClass::NumMoveSize(size));
	if (_freeLists[index].MaxSize() == batchNum)
	{
		_freeLists[index].MaxSize() += 1;  //慢启动
	}
	void* start = nullptr;
	void* end = nullptr;
	//实际从central cache拿到的个数
	size_t actualNum = CentralCache::GetInstance()->FetchRangeObj(start, end, batchNum, size);
	assert(actualNum > 0);

	if (actualNum == 1)
	{
		assert(start == end);
		return start;
	}
	else
	{
		//返回第一个对象给调用者！！！
		//其余的作为缓存推入ThreadCache的自由链表
		_freeLists[index].PushRange(NextObj(start), end, actualNum - 1);
		return start;
	}
}

//申请size字节
//可以这样写吗？？？不用加作用域？
void* ThreadCache::Allocate(size_t size)
{
	assert(size <= MAX_BYTES);
	//对齐的字节数
	size_t alignSize = SizeClass::RoundUp(size);
	//桶的索引下标
	size_t index = SizeClass::Index(size);
	if (!_freeLists[index].Empty())
	{
		return _freeLists[index].Pop();
	}
	else
	{
		//连接在这里建立啊
		//就是对齐的字节数
		return FetchFromCentralCache(index, alignSize);
	}
}

void ThreadCache::Deallocate(void* ptr,size_t size)
{
	assert(ptr);
	assert(size < MAX_BYTES);

	size_t index = SizeClass::Index(size);
	_freeLists[index].Push(ptr);

	if (_freeLists[index].Size() >= _freeLists[index].MaxSize())
	{
		ListTooLong(_freeLists[index], size);
	}

}

//
void ThreadCache::ListTooLong(FreeList& list, size_t size)
{
	void* start = nullptr;
	void* end = nullptr;
	list.PopRange(start, end, list.MaxSize());

	CentralCache::GetInstance()->ReleaseListToSpans(start, size);
}