#pragma once
//针对性能瓶颈采取基数数进行优化
#include "Common.h"

//语法：非类型模版参数
template <int BITS>
class TCMalloc_PageMap1 {
private:
	//2的BITS次方
	static const int LENGTH = 1 << BITS;
	void** array_;
public:
	//unsigned int
	typedef uintptr_t Number;

	//explicit防止编译器进行隐式类型转换
	//explicit防止编译器进行隐式类型转换
	explicit TCMalloc_PageMap1()
	{
		//计算数组的总字节数
		size_t size = sizeof(void*) << BITS;
		//将size对齐到页大小的倍数
		size_t alignSize = SizeClass::_RoundUp(size, 1 << PAGE_SHIFT);
		//
		array_ = (void**)SystemAlloc(alignSize >> PAGE_SHIFT);
		memset(array_, 0, sizeof(void*) << BITS);
	}
	//越界的含义
	void* get(Number k) const
	{
		if ((k >> BITS) > 0)
		{
			return NULL;
		}
		return array_[k];
	}
	//
	void set(Number k, void* v)
	{
		//页号映射span*
		array_[k] = v;
	}
};

////非类型模版参数
//template <int BITS>
//class TCMalloc_PageMap2 {
//private:
//	//根节点固定占用5位
//	static const int ROOT_BITS = 5;
//	//32个根节点
//	static const int ROOT_LENGTH = 1 << ROOT_BITS;
//
//	//叶子结点位数
//	static const int LEAF_BITS = BITS - ROOT_BITS;
//	//叶子结点的容量
//	static const int LEAF_LENGTH = 1 << LEAF_BITS;
//	//叶子结点的结构
//	struct Leaf {
//		void* values[LEAF_LENGTH];
//	};
//	//第一层的结构
//	Leaf* root_[ROOT_LENGTH];
//	//
//	/*void* (*allocator_)(size_t);*/
//public:
//	typedef uintptr_t Number;
//
//	//explicit禁止隐式拷贝，只能直接构造
//	explicit TCMalloc_PageMap2()
//	{
//		memset(root_, 0, sizeof(root_));
//
//		//预分配
//		PreallocateMoreMemory();
//	}
//
//	void* get(Number k) const 
//	{
//		const Number i1 = k >> LEAF_BITS;
//		const Number i2 = k & (LEAF_LENGTH - 1);
//		if ((k >> BITS) > 0 || root_[i1] == NULL)
//		{
//			return NULL;
//		}
//		return root_[i1]->values[i2];
//	}
//
//	void set(Number k, void* v)
//	{
//		const Number i1 = k >> LEAF_BITS;
//		const Number i2 = k & (LEAF_LENGTH - 1);
//		//
//		ASSERT(i1 < ROOT_LENGTH);
//		root_[i1]->values[i2] = v;
//	}
//	
//	//遍历从start到start+n-1的键，
//	//为每个根节点索引分配叶子结点
//	//???
//	bool Ensure(Number start, size_t n)
//	{
//		for (Number key = start; key <= start + n - 1;)
//		{
//			const Number i1 = key >> LEAF_BITS;
//
//			if (i1 >= ROOT_LENGTH)
//				return false;
//			if (root_[i1] == NULL)
//			{
//				static ObjectPool<Leaf> leafPool;
//				Leaf* leaf = (leaf*)leafPool.New();
//				memset(leaf, 0, sizeof(*leaf));
//				root_[i1] = leaf;
//			}
//			
//			key = ((key >> LEAF_BITS) + 1) << LEAF_BITS;
//		}
//		return true;
//	}
//	void PreallocateMoreMemory()
//	{
//		Ensure(0, 1 << BITS);
//	}
//};
//
//
//
////三层的基数数
////非类型模版参数
//template <int BITS>
//class TCMalloc_PageMap3
//{
//private:
//	static const int INTERIOR_BITS = (BITS + 2) / 3;
//	static const int INTERIOR_LENGTH = 1 << INTERIOR_BITS;
//
//	//叶节点为位数
//	static const int LEAF_BITS = BITS - 2 * INTERIOR_BITS;
//	static const int LEAF_LENGTH = 1 << LEAF_BITS;
//
//	//
//	struct Node
//	{
//		Node* ptrs[INTERIOR_LENGTH];
//	};
//	//
//	struct Leaf
//	{
//		void* values[LEAF_LENGTH];
//	};
//
//	Node* root_;
//	void* (*allocator_)(size_t);
//
//	Node* NewNode()
//	{
//		//
//		Node* result = reinterpret_cast<Node*>((*allocator)(sizeof(Node)));
//		if (result != NULL)
//		{
//			memset(result, 0, sizeof(*result));
//		}
//		return result;
//	}
//public:
//	typedef uintptr_t Number;
//	//传入malloc之类的
//	explicit TCMalloc_PageMap3(void* (*allocator)(size_t))
//	{
//		allocator_ = allocator;
//		root_ = NewNode();
//	}
//
//	void* get(Number k) const
//	{
//		const Number i1 = k >> (LEAF_BITS + INTERIOR_BITS);
//		const Number i2 = (k >> LEAF_BITS) & (INTERIOR_LENGTH - 1);
//		const Number i3 = k & (LEAF_LENGTH - 1);
//		if ((k >> BITS) > 0 ||
//			root_->ptrs[i1] == NULL || root_->ptrs[i1]->ptrs[i2] == NULL)
//		{
//			return NULL;
//		}
//		//强制指针类型转换
//		return reinterpret_cast<Leaf*>(root_->ptrs[i1]->ptrs[i2])->values[i3];
//	}
//	void set(Number k, void* v)
//	{
//		ASSERT(k >> BITS == 0);
//		const Number i1 = k >> (LEAF_BITS + INTERIOR_BITS);
//		const Number i2 = (k >> LEAF_BITS) & (INTERIOR_LENGTH - 1);
//		const Number i3 = k & (LEAF_LENGTH - 1);
//
//		reinterpret_cast<Leaf*>(root_->ptrs[i1]->ptrs[i2])->values[i3] = v;
//	}
//	//
//	bool Ensure(Number start, size_t n)
//	{
//		for (Number key = start; key <= start + n - 1;)
//		{
//			const Number i1 = key >> (LEAF_BITS + INTERIOR_BITS);
//			const Number i2 = key >> (LEAF_BITS) & (INTERIOR_LENGTH - 1);
//
//			if (i1 >= INTERIOR_LENGTH || i2 >= INTERIOR_LENGTH)
//				return false;
//			if (root_->ptrs[i1] == NULL)
//			{
//				Node* n = NewNode();
//				if (n == NULL)
//					return false;
//				root_->ptrs[i1] = n;
//			}
//			if (root_->ptrs[i1]->ptrs[i2] == NULL)
//			{
//				//分配器
//				//分配器没有函数体可以实例化吗？
//				Leaf* leaf = reinterpret_cast<Leaf*>((*allocator_)(sizeof(Leaf)));
//				if (leaf == NULL)
//					return false;
//				memset(leaf, 0, sizeof(*leaf));
//				root_->ptrs[i1]->ptrs[i2] = reinterpret_cast<Node*>(leaf);
//			}
//			//?
//			//以叶子节点覆盖范围为步长（非单个元素）
//			key = ((key >> LEAF_BITS) + 1) << LEAF_BITS;
//		}
//
//	}
//	void PreallocateMoreMemory() {
//	}
//};
//
