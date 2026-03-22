#pragma once
#include <iostream>
#include <new>  
#include <vector>
using std::cin;
using std::cout;

template<class T>
class ObjectPool
{
public:
	T* New()
	{
		T* obj = nullptr;
		if (_freeList)
		{
			//����ʹ�û��������ڴ�
			void* next = *((void**)_freeList);
			obj = (T*)_freeList;
			_freeList = next;
			
		}
		else
		{
			if (_remainBytes < sizeof(T))
			{
				_remainBytes = 128 * 1024;
				_memory = (char*)malloc(_remainBytes);
				if (_memory == nullptr)
				{
					//���쳣
					throw std::bad_alloc();
				}
			}
			//���ﵱʱ�ض����ˣ����������������е�Ҫ�󣬾�Ȼֱ������Ұָ����
			obj = (T*)_memory;
			size_t objSize = sizeof(T) < sizeof(void*) ? sizeof(void*) : sizeof(T);
			_memory += objSize;
			_remainBytes -= objSize;
			
		}
		//placement new���÷�
		//��C++���������ѷ�����ڴ��Ϲ�������һ�ַ�ʽ
		new(obj)T;
		return obj;
	}
	void Delete(T* obj)
	{
		obj->~T();
		// 回收对象到空闲链表
		*(void**)obj = _freeList;
		_freeList = obj;
	}

private:
	char* _memory = nullptr;
	size_t _remainBytes = 0;
	void* _freeList = nullptr;
};

struct TreeNode
{
	int _val;
	TreeNode* _left;
	TreeNode* _right;
	TreeNode()
		:_val(0)
		, _left(nullptr)
		, _right(nullptr)
	{
	}
};

//void TestObjectPool()
//{
//	// �����ͷŵ��ִ� 
//	const size_t Rounds = 3;
//	// ÿ�������ͷŶ��ٴ� 
//	const size_t N = 100000;
//	size_t begin1 = clock();
//	std::vector<TreeNode*> v1;
//	v1.reserve(N);
//	for (size_t j = 0; j < Rounds; ++j)
//	{
//		for (int i = 0; i < N; ++i)
//		{
//			v1.push_back(new TreeNode);
//		}
//		for (int i = 0; i < N; ++i)
//		{
//			delete v1[i];
//		}
//		v1.clear();
//	}
//	size_t end1 = clock();
//	ObjectPool<TreeNode> TNPool;
//	size_t begin2 = clock();
//	std::vector<TreeNode*> v2;
//	v2.reserve(N);
//	for (size_t j = 0; j < Rounds; ++j)
//	{
//		for (int i = 0; i < N; ++i)
//		{
//			v2.push_back(TNPool.New());
//		}
//		for (int i = 0; i < N; ++i)
//		{
//			TNPool.Delete(v2[i]);
//		}
//		v2.clear();
//	}
//	size_t end2 = clock();
//	cout << "new cost time:" << end1 - begin1 << std::endl;
//	cout << "object pool cost time:" << end2 - begin2 << std::endl;
//}