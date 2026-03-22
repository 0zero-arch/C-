#pragma once
#include "Common.h"

class CentralCache
{
public:
	//获取单例
	static CentralCache* GetInstance()
	{
		return &_sInst;
	}
	//获取一个非空的span
	//
	Span* GetOneSpan(SpanList& list, size_t byte_size);
	//从中心缓存获取一定数量的对象给thread cache
	size_t FetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size);
	//将一定数量的对象释放到span
	void ReleaseListToSpans(void* start, size_t byte_size);
private:
	SpanList _spanLists[NFREELIST];
private:
	//将构造函数设置为私有，以至于程序中只有一个单例
	CentralCache()
	{ }
	//禁用拷贝构造
	CentralCache(const CentralCache&) = delete;
	static CentralCache _sInst;  //唯一的一个对象
};