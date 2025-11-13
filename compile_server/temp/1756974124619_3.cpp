#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>

using namespace std;

class Solution
{
public:
    bool isPalindrome(int x)
    {
        // write your code here
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        1
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        

        return true;
    }
};
//下面的代码，我们不想让编译器编译时保留它，而是裁剪掉(g++ -D COMPILER_ONLINE)
//仅仅是为了让我们设计测试用例的时候，不要报错
#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif


void Test1()
{
    //通过定义临时对象，来完成方法的调用
    bool ret = Solution().isPalindrome(121);
    if(ret)
    {
        std::cout << "通过用例1，测试 121 通过...OK!" << std::endl;
    }
    else
    {
        std::cout << "没有通过用例1，测试 121 失败...FAILED!" << std::endl;
    }
}

void Test2()
{
    //通过定义临时对象，来完成方法的调用
    bool ret = Solution().isPalindrome(-10);
    if(!ret)
    {
        std::cout << "通过用例2，测试 -10 通过...OK!" << std::endl;
    }
    else
    {
        std::cout << "没有通过用例2，测试 -10 失败...FAILED!" << std::endl;
    }
}


int main()
{
    Test1();
    Test2();

    return 0;
}
