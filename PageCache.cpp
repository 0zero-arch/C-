#include "PageCache.h"

// 这里为什么能调用？不应该通过GetInstance函数进行调用吗？？？
PageCache PageCache::_sInst;

Span* PageCache::NewSpan(size_t k)
{
	//获取一个k页的span
	assert(k > 0);
	//
	if (k > NPAGES - 1)
	{
		//申请k页
		//只有要切分的页才要每一个页号都映射到span
		void* ptr = SystemAlloc(k);
		Span* span = _spanPool.New();

		//页号连续？两个SystemAlloc中
		//页的起始号
		span->_pageId = (PAGE_ID)ptr >> PAGE_SHIFT;
		//span管理多少页
		span->_n = k;
		/*_idSpanMap[span->_pageId] = span;*/
		_idSpanMap.set(span->_pageId, span);
		

		return span;
	}

	//第一步 先检查第k个桶里面有没有span
	if (!_spanLists[k].Empty())
	{
		//
		Span* kSpan = _spanLists[k].PopFront();
		//建立id和span的映射，
		//每个页号都能找到这个span
		for (PAGE_ID i = 0; i < kSpan->_n; i++)
		{
			/*_idSpanMap[kSpan->_pageId + i] = kSpan;*/
			_idSpanMap.set(kSpan->_pageId + i, kSpan);
		}
		
		return kSpan;
	}
	//查找后面
	for (size_t i = k + 1; i < NPAGES; i++)
	{
		if (!_spanLists[i].Empty())
		{
			//不为空
			Span* nSpan = _spanLists[i].PopFront();
			//切割
			Span* kSpan = new Span;
			kSpan->_pageId = nSpan->_pageId;
			kSpan->_n = k;
			//起始页号
			nSpan->_pageId += k;
			//包含多少页
			nSpan->_n -= k;

			_spanLists[nSpan->_n].PushFront(nSpan);

			//存储nSpan的首位页号和末尾页号和nSpan映射，
			//方便page cache回收内存
			/*_idSpanMap[nSpan->_pageId] = nSpan;
			_idSpanMap[nSpan->_pageId + nSpan->_n - 1] = nSpan;*/
			_idSpanMap.set(nSpan->_pageId, nSpan);
			_idSpanMap.set(nSpan->_pageId + nSpan->_n - 1, nSpan);

			//建立id和span的映射，方便central cache回收小块内存时，查找对应的span
			for (PAGE_ID i = 0; i < kSpan->_n; ++i)
			{
				/*_idSpanMap[kSpan->_pageId + i] = kSpan;*/
				_idSpanMap.set(kSpan->_pageId + i, kSpan);
			}
			
			return kSpan;
		}
	}
	// 走到这个位置就说明后面没有大页的span了
	// 这时就去找堆要一个128页的span
	Span* bigSpan = _spanPool.New();
	//向堆申请128页的内存，并返回起始地址给ptr
	void* ptr = SystemAlloc(NPAGES - 1);
	//起始页号
	bigSpan->_pageId = (PAGE_ID)ptr >> PAGE_SHIFT;
	bigSpan->_n = NPAGES - 1;

	_spanLists[bigSpan->_n].PushFront(bigSpan);
	return NewSpan(k);
}

//主要功能是通过对象地址快速定位其所属的内存控制块（Span）
Span* PageCache::MapObjectToSpan(void* obj)
{
	//地址得到所在的页号
	PAGE_ID id = ((PAGE_ID)obj >> PAGE_SHIFT);
	//
	auto ret = _idSpanMap.get(id);
	assert(ret != nullptr);
	return (Span*)ret;
}

//一遍又一遍
void PageCache::ReleaseSpanToPageCache(Span* span)
{
	//大于128 page直接还给堆
	if (span->_n > NPAGES - 1)
	{
		void* ptr = (void*)(span->_pageId << PAGE_SHIFT);
		SystemFree(ptr);
		//delete span;
		_spanPool.Delete(span);
		return;
	}
	//对span前后的页进行合并
	while (1)
	{
		//span上一个span的结尾的页号
		PAGE_ID prevID = span->_pageId - 1;
		/*auto ret = _idSpanMap.find(prevID);
		if (ret == _idSpanMap.end())
		{
			break;
		}*/
		auto ret = (Span*)_idSpanMap.get(prevID);
		if (ret == nullptr)
		{
			break;
		}
		//获取上一个span

		Span* prevSpan = ret;
		if (prevSpan->_isUse == true)
		{
			break;
		}
		//合并之后超过128页的span不合并
		if (prevSpan->_n + span->_n > NPAGES - 1)
		{
			break;
		}
		//进行合并
		span->_pageId = prevSpan->_pageId;
		span->_n += prevSpan->_n;

		_spanLists[prevSpan->_n].Erase(prevSpan);
		//释放描述结构
		_spanPool.Delete(prevSpan);
	}
	//向后合并
	while (1)
	{
		PAGE_ID nextId = span->_pageId + span->_n;
		/*auto ret = _idSpanMap.find(nextId);
		if (ret == _idSpanMap.end())
		{
			break;
		}*/
		auto ret = (Span*)_idSpanMap.get(nextId);
		if (ret == nullptr)
		{
			break;
		}
		Span* nextSpan = ret;
		if (nextSpan->_isUse == true)
		{
			break;
		}
		if (nextSpan->_n + span->_n > NPAGES - 1)
		{
			break;
		}
		span->_n += nextSpan->_n;
		_spanLists[nextSpan->_n].Erase(nextSpan);
		_spanPool.Delete(nextSpan);
	}
	//插入合并完成之后的span
	_spanLists[span->_n].PushFront(span);
	//本来？
	span->_isUse = false;

	/*_idSpanMap[span->_pageId] = span;
	_idSpanMap[span->_pageId + span->_n - 1] = span;*/
	_idSpanMap.set(span->_pageId, span);
	_idSpanMap.set(span->_pageId + span->_n - 1, span);
}