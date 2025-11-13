#pragma once

#include <iostream>
#include <string>
#include "util.hpp"

namespace ns_log
{
    using namespace ns_util;
    // 日志等级
    enum
    {
        INFO, // 信息
        DEBUG, // 调试
        WARNING, // 警告
        ERROR, // 错误 -- 可能导致系统崩溃 -- 用户
        FATAL // 严重错误 -- 系统崩溃
    };

    inline std::ostream &Log(const std::string &level, const std::string &file_name, int line)
    {
        std::string message = "[";
        message += level;
        message += "]";

        message += "[";
        message += file_name;
        message += "]";

        message += "[";
        message += std::to_string(line);
        message += "]";

        //日志时间戳
        message += "[";
        message += TimeUtil::GetTimeStamp();
        message += "]";

        std::cout << message; //不要endl

        return std::cout;
    }

    //给宏参带#可以将宏名称以字符串的形式展示
    //开放式日志
    #define LOG(level) Log(#level, __FILE__, __LINE__)
}