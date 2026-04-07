# 项目一：高性能内存池
## 1、malloc的底层实现
<font style="color:rgba(0, 0, 0, 0.9);">为什么需要内存分配器？</font>

// 直接用系统调用有什么问题？

```cpp
// 直接用系统调用有什么问题？
void* p = mmap(nullptr, 4096, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
// 问题1：每次分配都进内核，太慢（系统调用开销大）
// 问题2：最小4KB，浪费严重
// 问题3：频繁分配/释放会产生大量碎片

// malloc 的本质：用户态的"批发商"
// 一次性从内核批发大块内存，零售给小对象
```

### 1.1 ptmalloc和mmap的关系
ptmalloc是glibc里的内存分配器，负责管理程序中的堆内存。

mmap是Linux的系统调用，用来想内核申请一块独立的虚拟内存。

当ptmalloc不够内存时，也就是需要申请的内存过大时，会调用mmap去OS那里批发大块内存。

### 1.2 如何分工
小内存(<128KB):ptmalloc用brk扩展堆，自己管理、复用。

大内存(>=129KB):ptmalloc直接调用mmap,单独分配一块。

释放：

brk小内存：free后留在ptmalloc池子里复用。

mmap大内存：free直接munmap还给内核。

总结：ptmalloc是管家,mmap是它向OS借大内存的工具。

## 2、ptmalloc的完整架构
<img src="https://cdn.nlark.com/yuque/0/2026/png/58676627/1775566810636-ecceccb2-1222-4f81-99cd-46f474c1d07f.png" width="310" title="" crop="0,0,1,1" id="ucdac2164" class="ne-image">



### 2.1 arena详解
为什么需要多个arena?

假设线程A，B共享一个arena,那么他们就要有锁的竞争。如果所有线程共享一个arena，那么锁的竞争势必就会很激烈，因此需要引入多个arena让线程轮询绑定，分散锁的压力。

### 2.2 ptmalloc的内存块结构
<img src="https://cdn.nlark.com/yuque/0/2026/png/58676627/1775568127096-b5254531-320c-4776-a58d-c8bacec98887.png" width="274.6666666666667" title="" crop="0,0,1,1" id="u17802f06" class="ne-image">

(我的天呀，才发现我其实根本不懂malloc....)

这个课还可以，下去自己看吧~

[https://www.bilibili.com/video/BV1314y1h7PQ/?spm_id_from=333.337.search-card.all.click&vd_source=64c67e7628a0602c6312a80e6ac8754e](https://www.bilibili.com/video/BV1314y1h7PQ/?spm_id_from=333.337.search-card.all.click&vd_source=64c67e7628a0602c6312a80e6ac8754e)

国外的优质资源：

[https://comp.anu.edu.au/courses/comp2310/labs/05-malloc/](https://comp.anu.edu.au/courses/comp2310/labs/05-malloc/)

### 2.3 备战面试中的一点心得
今天是周二，我是周五下午有一个字节的面试，我现在的心态实际上是有问题的，我现在一直想的是周五就要考试了，我现在得把所有知识都学完才能面试通过，这实际上是不可能学完的，因此我会越来越焦虑。但是换个角度来想的是我不应该为了面试而赶路学习，而是面试也是学习的一个环节，只有这样才能以一个学习者的心态去学习以及思考，而不是认为自己应该什么都懂，这样你的心态才能永远平衡~面试前最多看看别人大佬的面经做到心中有数即可，到时候再临场发挥，因为面试官更看重的不是你的知识或者技能而是你的潜力。什么是潜力呢？就是你思维的高度，或者说以管理者的思维去思考技术该怎么做。

以上是我的一点想法，主要是真的突然感觉啥都不会崩溃了呜呜~，但是还得学。



