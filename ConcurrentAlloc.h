#pragma once

#include "Common.h"
#include "ThreadCache.h"
#include "PageCache.h"
#include "ObjectPool.h"

static void* ConcurrentAlloc(size_t size)
{
	if (size > MAX_BYTES)
	{
		//先对齐
		size_t alignSize = SizeClass::RoundUp(size);
		//这块大内存需要的页数
		size_t kpage = alignSize >> PAGE_SHIFT;

		PageCache::GetInstance()->_pageMtx.lock();
		//开一个kpage页大小的span
		Span* span = PageCache::GetInstance()->NewSpan(kpage);
		//这里的是没有对齐之前的大小，和释放的时候有关系
		span->_objSize = size;
		PageCache::GetInstance()->_pageMtx.unlock();

		void* ptr = (void*)(span->_pageId << PAGE_SHIFT);
		return ptr;
	}
	else
	{
		if (pTLSThreadCache == nullptr)
		{
			static ObjectPool<ThreadCache> tcPool;
			pTLSThreadCache = tcPool.New();  //实现线程独立
		}
		return pTLSThreadCache->Allocate(size);
	}
}

//
static void ConcurrentFree(void* ptr)
{
	//通过指针找到对应的哪个span
	Span* span = PageCache::GetInstance()->MapObjectToSpan(ptr);
	//span被切分的单位记录下来再span里面
	size_t size = span->_objSize;

	if (size > MAX_BYTES)
	{
		//
		PageCache::GetInstance()->_pageMtx.lock();
		PageCache::GetInstance()->ReleaseSpanToPageCache(span);
		PageCache::GetInstance()->_pageMtx.unlock();
	}
	else
	{
		//
		assert(pTLSThreadCache);
		pTLSThreadCache->Deallocate(ptr, size);
	}
}