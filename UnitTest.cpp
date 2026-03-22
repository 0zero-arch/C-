//#include "ObjectPool.h"
//#include "ConcurrentAlloc.h"
//
//void Alloc1()
//{
//	for (size_t i = 0; i < 5; i++)
//	{
//		void* ptr = ConcurrentAlloc(6);
//	}
//}
//
//
//void Alloc2()
//{
//	for (size_t i = 0; i < 5; i++)
//	{
//		void* ptr = ConcurrentAlloc(7);
//	}
//}
//
//void TLSTest()
//{
//	std::thread t1(Alloc1);
//	t1.join();
//	std::thread t2(Alloc2);
//	t2.join();
//}
//
//void TestConcurrentAlloc1()
//{
//	void* p1 = ConcurrentAlloc(6);
//	void* p2 = ConcurrentAlloc(7);
//	void* p3 = ConcurrentAlloc(8);
//	void* p4 = ConcurrentAlloc(9);
//	void* p5 = ConcurrentAlloc(10);
//	
//
//	cout << p1 << endl;
//	cout << p2 << endl;
//	cout << p3 << endl;
//	cout << p4 << endl;
//	cout << p5 << endl;
//	
//	//接下来看释放的流程
//	//
//	ConcurrentFree(p1,6);
//	ConcurrentFree(p2,7);
//	ConcurrentFree(p3,8);
//	ConcurrentFree(p4,9);
//	ConcurrentFree(p5,10);
//	
//
//}
//
////int main()
////{
////	/*TLSTest();*/
////	TestConcurrentAlloc1();
////	//接下来就是调试动态观察，并找出bug
////	//程序中是有问题的，申请内存的时候有问题
////	//problem1:spanlist双向链表的头节点的next和prior指针应该指向自己
////	//problem2: 一段释放锁的代码没有写
////	return 0;
////}