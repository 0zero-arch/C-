#pragma once

#include "Common.h"
#include "ObjectPool.h"
#include "PageMap.h"

class PageCache
{
public:
	static PageCache* GetInstance()
	{
		return &_sInst;
	}

	//？
	Span* MapObjectToSpan(void* obj);

	//释放空闲的span回到Pagecache，并合并相邻的span
	void ReleaseSpanToPageCache(Span* span);
	
	//获取一个k页的span
	Span* NewSpan(size_t k);

	std::mutex _pageMtx;

	

private:
	//应该是把0号位置让出来了
	SpanList _spanLists[NPAGES];
	ObjectPool<Span> _spanPool;

	//咱们的话就一步到位了哈
	PageCache()
	{
	}
	PageCache(const PageCache&) = delete;

	//
	/*std::unordered_map<PAGE_ID, Span*> _idSpanMap;*/
	//                32 -  13
	//用19个比特位能表示所有的页号
	TCMalloc_PageMap1<32 - PAGE_SHIFT> _idSpanMap;


	static PageCache _sInst;
};