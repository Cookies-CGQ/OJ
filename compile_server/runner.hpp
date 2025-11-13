#pragma once

#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>

#include "../comm/log.hpp"
#include "../comm/util.hpp"

namespace ns_runner
{
    using namespace ns_log;
    using namespace ns_util;

    class Runner
    {
    public:
        Runner(){}
        ~Runner(){}
    public:

        // 设置资源限制
        static void SetProcLimit(int cpu_limit, int mem_limit)
        {
            struct rlimit rlim_cpu;
            rlim_cpu.rlim_cur = cpu_limit;
            rlim_cpu.rlim_max = RLIM_INFINITY; // 最大限制
            setrlimit(RLIMIT_CPU, &rlim_cpu);

            struct rlimit rlim_mem;
            rlim_mem.rlim_cur = mem_limit * 1024; // 单位为KB
            rlim_mem.rlim_max = RLIM_INFINITY; // 最大限制
            setrlimit(RLIMIT_AS, &rlim_mem);
        }

        //指明文件名即可，不需要代理路径，不需要带后缀
        //返回值 > 0：程序异常，退出时收到了信号，返回值就是对应的信号编号
        //返回值 = 0：程序正常退出
        //返回值 < 0：内部错误
        //cpu_limit单位为秒，表示程序运行的最大时间，如果超过这个时间，则程序会被杀死
        //mem_limit单位为KB，表示程序运行的最大内存，如果超过这个内存，则程序会被杀死
        static int Run(const std::string& file_name, int cpu_limit, int mem_limit)
        {
            std::string _execute = PathUtil::Exe(file_name);
            std::string _stdin = PathUtil::Stdin(file_name);
            std::string _stdout = PathUtil::Stdout(file_name);
            std::string _stderr = PathUtil::Stderr(file_name);

            umask(0); 
            // 打开标准输入文件
            int _stdin_fd = open(_stdin.c_str(), O_CREAT | O_RDONLY, 0644);
            if(_stdin_fd < 0)
            {
                LOG(WARNING) << "没有成功形成stdin文件" << "\n";
                return -1;
            }
            // 打开标准输出文件
            int _stdout_fd = open(_stdout.c_str(), O_CREAT | O_WRONLY, 0644);
            if(_stdout_fd < 0)
            {
                LOG(WARNING) << "没有成功形成stdout文件" << "\n";
                return -1;
            }
            // 打开标准错误文件
            int _stderr_fd = open(_stderr.c_str(), O_CREAT | O_WRONLY, 0644);
            if(_stderr_fd < 0)
            {
                LOG(WARNING) << "没有成功形成stderr文件" << "\n";
                return -1;
            }
            
            pid_t pid = fork();
            if(pid < 0)
            {
                LOG(WARNING) << "运行时fork失败" << "\n";
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2;
            }
            else if(pid == 0)
            {
                // 子进程
                dup2(_stdin_fd, 0);
                dup2(_stdout_fd, 1);
                dup2(_stderr_fd, 2);

                // 设置资源限制
                SetProcLimit(cpu_limit, mem_limit);

                execl(_execute.c_str(), _execute.c_str(), nullptr);
                exit(1);
            }
            else
            {
                // 父进程
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                int status = 0; 
                waitpid(pid, &status, 0);
                //程序运行异常，一定是因为收到了信号
                LOG(INFO) << "运行完毕，info：" << (status & 0x7F) << "\n";
                return status & 0x7F;
            }
        }
    };
}