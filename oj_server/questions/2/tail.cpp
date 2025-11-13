//下面的代码，我们不想让编译器编译时保留它，而是裁剪掉(g++ -D COMPILER_ONLINE)
//仅仅是为了让我们设计测试用例的时候，不要报错
#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif


void Test1()
{
    //通过定义临时对象，来完成方法的调用
    std::vector<int> nums = {1, 2, 3, 4, 5};
    int ret = Solution().MaxNum(nums);
    if(ret == 5)
    {
        std::cout << "通过用例1，测试 1,2,3,4,5 通过...OK!" << std::endl;
    }
    else
    {
        std::cout << "没有通过用例1，测试 1,2,3,4,5 失败...FAILED!" << std::endl;
    }
}

void Test2()
{
    //通过定义临时对象，来完成方法的调用
    std::vector<int> nums = {-1, -2, -3, -4, -5};
    int ret = Solution().MaxNum(nums);
    if(ret == -1)
    {
        std::cout << "通过用例2，测试 -1,-2,-3,-4,-5 通过...OK!" << std::endl;
    }
    else
    {
        std::cout << "没有通过用例2，测试 -1,-2,-3,-4,-5 失败...FAILED!" << std::endl;
    }
}


int main()
{
    Test1();
    Test2();

    return 0;
}