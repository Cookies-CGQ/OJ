#pragma once

#include <jsoncpp/json/json.h>
#include <signal.h>
#include <unistd.h>

#include "compiler.hpp"
#include "runner.hpp"
#include "../comm/log.hpp"
#include "../comm/util.hpp"

namespace ns_compile_and_run
{
    using namespace ns_log;
    using namespace ns_util;
    using namespace ns_compiler;
    using namespace ns_runner;

    class CompileAndRun
    {
    public:
        //>0：进程收到了信号导致异常崩溃
        //<0：进程整个过程非运行报错（代码为空，编译报错）
        //=0：整个过程全部完成
        static std::string CodeToDesc(int code, const std::string& file_name)
        {
            std::string desc;
            switch(code)
            {
                case 0:
                    desc = "编译运行成功";
                    break;
                case -1:
                    desc = "提交代码为空";
                    break;
                case -2:
                    desc = "未知错误";
                    break;
                case -3:
                    //desc = "编译错误";
                    FileUtil::ReadFile(PathUtil::CompilerError(file_name), &desc, true);
                    break;
                case SIGABRT:
                    desc = "内存超过范围";
                    break;
                case SIGXCPU:
                    desc = "CPU时间超限";
                    break;
                case SIGFPE:
                    desc = "浮点数溢出";
                    break;
                default:
                    desc = "未知：" + std::to_string(code);
                    break;
            }

            return desc;
        }

        static void RemoveTempFile(const std::string& file_name)
        {
            //清理文件的个数是不确定的，但是有哪些是我们知道的
            std::string _src = PathUtil::Src(file_name);
            if(FileUtil::IsFileExists(_src))
            {
                unlink(_src.c_str());
            }

            std::string _exe = PathUtil::Exe(file_name);
            if(FileUtil::IsFileExists(_exe))
            {
                unlink(_exe.c_str());
            }

            std::string _compile_error = PathUtil::CompilerError(file_name);
            if(FileUtil::IsFileExists(_compile_error))
            {
                unlink(_compile_error.c_str());
            }

            std::string _stdout = PathUtil::Stdout(file_name);
            if(FileUtil::IsFileExists(_stdout))
            {
                unlink(_stdout.c_str());
            }

            std::string _stderr = PathUtil::Stderr(file_name);
            if(FileUtil::IsFileExists(_stderr))
            {
                unlink(_stderr.c_str());
            }

            std::string _stdin = PathUtil::Stdin(file_name);
            if(FileUtil::IsFileExists(_stdin))
            {
                unlink(_stdin.c_str());
            }
        }
        // 输入：
        //     input：用户给自己提交的代码对应的输入  //这里暂时不做处理
        //     code：用户提交的代码
        //     cpu_limit：程序运行的cpu限制
        //     mem_limit：程序运行的内存限制
        // 输出：
        //     必填
        //     status：状态码
        //     reason：请求结果
        //     选填
        //     stdout：用户代码的输出
        //     stderr：程序运行完的错误结果
        //
        // 参数；
        //     in_json: {"code": "#include...", "input": "1 2 3", "cpu_limit": 1000, "mem_limit": 1024}
        //     out_json: {"status": 0, "reason": "success", "stdout": "1 2 3", "stderr": ""}
        static void Start(const std::string &in_json, std::string *out_json)
        {
            Json::Value in_value;
            Json::Reader reader;
            reader.parse(in_json, in_value);

            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();

            int status_code = 0;
            Json::Value out_value;
            int run_result = 0;
            std::string file_name;

            // 没有提交代码
            if (code.size() == 0)
            {
                status_code = -1;
                goto END;
            }

            // 形成唯一文件名，形成的文件名只具有唯一性，没有目录没有后缀
            // 毫秒级时间戳 + 原子性递增唯一值：来保证唯一性
            file_name = FileUtil::UniqFileName();
            // 将代码写入文件
            if (!FileUtil::WriteFile(PathUtil::Src(file_name), code)) // 形成临时src文件
            {
                status_code = -2;
                goto END;
            }

            // 编译
            if (!Compiler::Compile(file_name))
            {
                status_code = -3;
                goto END;
            }

            //运行
            run_result = Runner::Run(file_name, cpu_limit, mem_limit);
            if (run_result < 0)
            {
                status_code = -2;
                goto END;
            }
            else if (run_result > 0)
            {
                // 程序运行崩溃
                status_code = run_result;
                goto END;
            }
            else
            {
                //运行成功
                status_code = 0;
            }
        END:
            out_value["status"] = status_code;
            out_value["reason"] = CodeToDesc(status_code,file_name);
            if(status_code == 0)
            {
                //整个过程全部成功
                std::string _stdout;
                FileUtil::ReadFile(PathUtil::Stdout(file_name), &_stdout, true);
                out_value["stdout"] = _stdout;

                std::string _stderr;
                FileUtil::ReadFile(PathUtil::Stderr(file_name), &_stderr, true);
                out_value["stderr"] = _stderr;
            }

            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            RemoveTempFile(file_name);
        }
    };
}