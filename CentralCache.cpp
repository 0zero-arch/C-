#include "CentralCache.h"
#include "PageCache.h"
CentralCache CentralCache::_sInst;
// ��ȡһ���ǿյ�span
//�������壺SpanList& list�����뻺���е�ĳ��Ͱ�����������ڲ��һ����Span���������е�ÿ��Span���ܰ���������е��ڴ����
//size_t size��ÿ���ڴ����Ĵ�С�������зִ���ڴ�Ϊ���С���󣬲�ȷ��ÿ������Ĵ�С��
Span* CentralCache::GetOneSpan(SpanList& list, size_t size)
{
	// 这段代码遍历传入的span链表，查找有没有空闲对象可分配的span。
	// 如果找到有可用空闲对象的span（即_freeList不为空），就立即返回该span指针。
	// 如果整条链表都没有可用的span，说明central cache没有可分配对象，此时需要解锁互斥锁，
	// 以便其他线程能够访问或修改该链表。
	Span* it = list.Begin();
	while (it != list.End())
	{
		// 找到有空闲对象的span就返回
		if (it->_freeList != nullptr)
		{
			return it;
		}
		else
		{
			it = it->_next;
		}
	}
	// 链表里没有可用span，解锁互斥锁
	list._mtx.unlock();

	//�ߵ�����˵û�п���span�ˣ�ֻ����page cacheҪ
	PageCache::GetInstance()->_pageMtx.lock();
	//???ok������
	// ����д�ǲ��еģ�Ϊʲô��
	//_sInst._pageMtx.lock();
	//�����Ǹ���size�Ĵ�С��̬�ķ���ҳ������
	Span* span = PageCache::GetInstance()->NewSpan(SizeClass::NumMovePage(size));
	span->_isUse = true;
	//_objSize��ÿ���ڴ����Ĵ�С�������зִ���ڴ�Ϊ���С���󣬲�ȷ��ÿ������Ĵ�С��
	span->_objSize = size;
	//
	PageCache::GetInstance()->_pageMtx.unlock();
	//������һ��span
	//��ҳ��ת��Ϊ�ֽ���
	char* start = (char*)(span->_pageId << PAGE_SHIFT);
	size_t bytes = span->_n << PAGE_SHIFT;
	char* end = start + bytes;
	//start����ʵ���ڴ���ʼ��ַ
	span->_freeList = start;
	start += size;
	void* tail = span->_freeList;
	int i = 1;
	while (start < end)
	{
		++i;
		NextObj(tail) = start;
		tail = start;
		start += size;
	}
	NextObj(tail) = nullptr;

	list._mtx.lock();
	//û�е�����
	list.PushFront(span);

	return span;
}

// �����Ļ����ȡһ�������Ķ����thread cache
size_t CentralCache::FetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size)
{
	//��ȡsize��С��Ӧ��Ͱ�������±�
	size_t index = SizeClass::Index(size);
	//��һ����
	_spanLists[index]._mtx.lock();
	Span* span = GetOneSpan(_spanLists[index], size);
	assert(span);
	//�����ʵӦ�ò��ð�
	assert(span->_freeList);

	// ��span�л�ȡbatchNum������
	// �������batchNum�����ж����ö���
	//���Ҫ�޸ĵ���start�����ı����Ļ�
	start = span->_freeList;
	end = start;
	size_t i = 0;
	size_t actualNum = 1; //
	while (i < batchNum - 1 && NextObj(end) != nullptr)
	{
		//����û�нṹ��ģ�ֻ�ܶ��ڴ�ֱ�ӷ���
		end = NextObj(end); 
		i++;
		++actualNum;
	}
	span->_freeList = NextObj(end);
	NextObj(end) = nullptr;  //�������С�Ѿ���8��
	span->_useCount += actualNum;

	//// �����ϵ�
	int j = 0;
	void* cur = start;
	while (cur)
	{
		cur = NextObj(cur);
		++j;
	}

	if (j != actualNum)
	{
		int x = 0;
	}
	_spanLists[index]._mtx.unlock();
	return actualNum;
}

//thread cache��̫���ˣ���Ҫ��central cache
void CentralCache::ReleaseListToSpans(void* start, size_t size)
{
	size_t index = SizeClass::Index(size);
	_spanLists[index]._mtx.lock();
	while (start)
	{
		void* next = NextObj(start);
		//start��ַ���ڵ�span��
		//�Ѿ��ҵ�span�˲�����0nȥ����
		Span* span = PageCache::GetInstance()->MapObjectToSpan(start);
		//�൱��ͷ��
		NextObj(start) = span->_freeList;
		span->_freeList = start;
		span->_useCount--;
		//����ڵ�һ���ͷ�;�з�����������еڶ����ͷ�
		if (span->_useCount == 0)
		{
			_spanLists[index].Erase(span);
			//���õ����Ҳ����ڴ�
			//��Ϊ���������ҳ�ŵģ�����ҳ������
			//��ʱ���Ի���ɵ�ַ
			span->_freeList = nullptr;
			span->_next = nullptr;
			span->_prev = nullptr;

			_spanLists[index]._mtx.unlock();

			PageCache::GetInstance()->_pageMtx.lock();
			PageCache::GetInstance()->ReleaseSpanToPageCache(span);
			PageCache::GetInstance()->_pageMtx.unlock();
			_spanLists[index]._mtx.lock();
		}
		start = next;

	}
	_spanLists[index]._mtx.unlock();
}