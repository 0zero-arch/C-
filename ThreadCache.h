#pragma once

#include "Common.h"

class ThreadCache
{
public:
	void* Allocate(size_t size);
	void Deallocate(void* ptr, size_t size);

	//从中心缓存获取对象
	void* FetchFromCentralCache(size_t index, size_t size);

	//释放对象时，链表过长，回收内存回到中心缓存
	void ListTooLong(FreeList& list, size_t size);
private:
	//
	FreeList _freeLists[NFREELIST];  //208个结点
};

// TLS thread local storage
//类指针
static _declspec(thread) ThreadCache* pTLSThreadCache = nullptr;