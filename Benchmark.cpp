#include "ConcurrentAlloc.h"

void BenchmarkMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
	//nworks应该是几个线程
	std::vector<std::thread> vthread(nworks);
	//原子类型，避免多个线程同时修改导致数据竞争
	std::atomic<size_t> malloc_costtime = 0;
	std::atomic<size_t> free_costtime = 0;

	for (size_t k = 0; k < nworks; k++)
	{
		//lambda
		//[&,k]是捕获列表
		//&表示以引用方式捕获所有外部变量
		//k表示按值方式单独捕获变量k
		vthread[k] = std::thread([&,k]() {
			//匿名函数的函数体
			std::vector<void*> v;
			//预分配ntimes个指针的空间
			v.reserve(ntimes);

			for (size_t j = 0; j < rounds; ++j)
			{
				//每一轮的
				size_t begin1 = clock();
				for (size_t i = 0; i < ntimes; i++)
				{
					v.push_back(malloc(16));
				}
				size_t end1 = clock();

				//释放计时
				size_t begin2 = clock();
				for (size_t i = 0; i < ntimes; i++)
				{
					free(v[i]);
				}
				size_t end2 = clock();
				//it seems to really refine your soul
				//v.clear()清空vector，为下一轮测试准备
				// （此时内存已释放，vector仅释放指针存储空间）。
				v.clear();

				malloc_costtime += (end1 - begin1);
				free_costtime += (end2 - begin2);
			}
		});
	}
	//what if there is not &
	for (auto& t : vthread)
	{
		t.join();
	}

	printf("%u个线程并发执行%u轮次，每轮次malloc %u次: 花费：%u ms\n",
		nworks, rounds, ntimes, malloc_costtime.load());

	printf("%u个线程并发执行%u轮次，每轮次free %u次: 花费：%u ms\n",
		nworks, rounds, ntimes, free_costtime.load());

	printf("%u个线程并发malloc&free %u次，总计花费：%u ms\n",
		nworks, nworks * rounds * ntimes, malloc_costtime.load() + free_costtime.load());
}

void BenchmarkConcurrentMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
	std::vector<std::thread> vthread(nworks);
	std::atomic<size_t> concurrent_malloc_costtime = 0;
	std::atomic<size_t> free_costtime = 0;

	for (size_t k = 0; k < nworks; k++)
	{
		//&表示外面的值以引用的形式看到
		//k表示k这个变量是以数值（拷贝）的形式看到
		vthread[k] = std::thread([&,k]() {
			//线程要执行的函数
			//用来管理申请的空间
			std::vector<void*> v; //对命名还是要更自信一点
			v.reserve(ntimes);
			for (size_t i = 0; i < rounds; i++)
			{
				size_t begin1 = clock();
				for (size_t j = 0; j < ntimes; j++)
				{
					//申请空间,从头开始
					v.push_back(ConcurrentAlloc(16));

				}
				size_t end1 = clock();
				/*concurrent_malloc_costtime += (end1 - begin1);
				printf("%u个线程并发执行%u轮次，每轮次concurrent alloc %u次: 花费：%u ms\n",
					nworks, rounds, ntimes, concurrent_malloc_costtime.load());*/
				//说明是释放的时候有问题
				size_t begin2 = clock();
				//释放空间
				for (size_t j = 0; j < ntimes; j++)
				{
					//正好从这里切入吧
					ConcurrentFree(v[j]);
				}
				size_t end2 = clock();
				concurrent_malloc_costtime += (end1 - begin1);
				free_costtime += (end2 - begin2);

				//清空v
				v.clear();
			}
		});
	}

	for (auto& i : vthread)
	{
		i.join();
	}

	printf("%u个线程并发执行%u轮次，每轮次concurrent alloc %u次: 花费：%u ms\n",
		nworks, rounds, ntimes, concurrent_malloc_costtime.load());

	printf("%u个线程并发执行%u轮次，每轮次concurrent dealloc %u次: 花费：%u ms\n",
		nworks, rounds, ntimes, free_costtime.load());

	printf("%u个线程并发concurrent alloc&dealloc %u次，总计花费：%u ms\n",
		nworks, nworks * rounds * ntimes, concurrent_malloc_costtime.load() + free_costtime.load());
}

//项目就做完了。接下来写报告用markdown写然后是读谷歌源代码把一些问题给提升一下
int main()
{
	//现在崩了来调试吧，
	size_t n = 10000;
	cout << "================================================" << endl;
	BenchmarkMalloc(n, 4, 10);
	cout << endl << endl;

	BenchmarkConcurrentMalloc(n, 4, 10);
	cout << "================================================" << endl;

	return 0;
}