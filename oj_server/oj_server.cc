#include <iostream>
#include <signal.h>
#include <httplib.h>
#include "oj_control.hpp"
#include "../comm/util.hpp"
#include "../comm/log.hpp"

using namespace httplib;
using namespace ns_control;
using namespace ns_util;
using namespace ns_log;

static Control *ctrl_ptr = nullptr;

const std::string root_path = "./wwwroot/";

void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

void GetHtml(std::string *html, const std::string &path_name)
{
    FileUtil::ReadFile(root_path + path_name, html, true);
}

int main()
{
    // 使用ctrl+\，重新上线所有编译机器
    signal(SIGQUIT, Recovery);

    // 用户请求的服务路由功能
    Server svr;
    // 控制模块
    Control ctrl;
    ctrl_ptr = &ctrl;

    Authentication_model auth_service;

    // 注册路由
    //  允许跨域请求（前端可能在不同端口运行）
    svr.set_pre_routing_handler([](const Request &req, Response &res)
    {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        
        // 处理 OPTIONS 预检请求
        if (req.method == "OPTIONS") {
            res.status = 200;
            return Server::HandlerResponse::Handled;
        }
        return Server::HandlerResponse::Unhandled; 
    });

    // 登录接口（POST /api/login）
    // req:
    //      {
    //         "username_or_email": "string",
    //         "password": "string",
    //         "remember_me": true
    //     }
    // res:
    //      {
    //         "success": true,
    //         "message": "登录成功"
    //     }
    svr.Post("/api/login", [&](const Request &req, Response &res)
    {
        try 
        {
            njson req_data = njson::parse(req.body);
            std::string username_or_email = req_data["username_or_email"];
            std::string password = req_data["password"];
            bool remember_me = req_data["remember_me"];

            // 调用登录逻辑
            Authentication_model auth;
            auto [success, msg] = auth.login(username_or_email, password, remember_me);

            // 构造响应
            njson res_data;
            res_data["success"] = success;
            res_data["message"] = msg;
            res.set_content(res_data.dump(), "application/json; charset=utf-8");
        } 
        catch (const std::exception& e) 
        {
            njson err_res;
            err_res["success"] = false;
            err_res["message"] = "请求格式错误";
            res.set_content(err_res.dump(), "application/json; charset=utf-8");
        }
    });

    // 注册接口（POST /api/register）
    // req:
    //      {
    //         "username": "string",
    //         "email": "string",
    //         "password": "string"
    //     }
    // res:
    //      {
    //         "success": true,
    //         "message": "注册成功"
    //     }
    svr.Post("/api/register", [&](const Request &req, Response &res)
    {
        try 
        {
            // 解析请求JSON
            njson req_data = njson::parse(req.body);
            std::string username = req_data["username"];
            std::string email = req_data["email"];
            std::string password = req_data["password"];

            // 调用注册逻辑
            Authentication_model auth;
            auto [success, msg] = auth.register_user(username, email, password);

            // 构造响应
            njson res_data;
            res_data["success"] = success;
            res_data["message"] = msg;
            res.set_content(res_data.dump(), "application/json; charset=utf-8");
        } 
        catch (const std::exception& e) 
        {
            njson err_res;
            err_res["success"] = false;
            err_res["message"] = "请求格式错误";
            res.set_content(err_res.dump(), "application/json; charset=utf-8");
        }
    });

    // 获取所有的题目列表a
    svr.Get("/all_questions", [&ctrl](const Request &req, Response &res)
    {
        //返回包含所有题目的html网页
        std::string html;
        ctrl.AllQuestions(&html);

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 用户要根据题目编号，获取题目内容
    //  /question/100，正则表达式匹配题目编号
    //  R"()"，保持原始字符串raw string
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &res)
    {
        // matches 是存放正则表达式捕获组匹配结果的容器。
        // 当服务器定义了一个包含捕获组（用圆括号 () 表示）的正则表达式路由时，任何匹配该路由的请求，
        // 其 URL 中与捕获组对应的部分就会被提取出来，并按顺序存入这个容器。
        std::string number = req.matches[1];
        std::string html;
        ctrl.Question(number, &html);

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 用户提交代码，使用我们的判题功能（1.每道题的测试用例； 2.compile_and_run）
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &res)
    {
        std::string number = req.matches[1];
        std::string result_json;
        ctrl.Judge(number, req.body, &result_json);

        res.set_content(result_json, "application/json; charset=utf-8"); 
    });

    // 获取所有讨论区的文章列表
    svr.Get("/all_discussions", [&ctrl](const Request &req, Response &res)
    {
        std::string html;
        ctrl.AllArticles(&html);

        //----------------------
        //std::cout << html << std::endl;
        //----------------------

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 获取指定文章内容
    svr.Get(R"(/discussion/(\d+))", [&ctrl](const Request &req, Response &res)
    {
        std::string number = req.matches[1];
        std::string html;
        ctrl.OneArticle(std::stoull(number), &html);

        //std::cout << html << std::endl;

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 注册about页面路由
    svr.Get("/about", [&ctrl](const Request &req, Response &res)
    {
        std::string html;
        GetHtml(&html, "about.html");  

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 注册用户注册路由
    svr.Get("/register", [&ctrl](const Request &req, Response &res)
    {
        std::string html;
        GetHtml(&html, "register.html");  

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 注册用户登录路由
    svr.Get("/login", [&ctrl](const Request &req, Response &res)
    {
        std::string html;
        GetHtml(&html, "login.html");

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    // 注册竞赛路由
    svr.Get("/contests", [&ctrl](const Request &req, Response &res)
    {
        std::string html;
        GetHtml(&html, "contests.html");

        res.set_content(html, "text/html; charset=utf-8"); 
    });

    svr.set_base_dir(root_path);

    // 启动服务
    ns_log::LOG(INFO) << "Server is running on http://0.0.0.0:8010" << '\n';
    svr.listen("0.0.0.0", 8010);

    return 0;
}