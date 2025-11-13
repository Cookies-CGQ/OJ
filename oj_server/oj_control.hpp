#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <mutex>
#include <cassert>
#include <jsoncpp/json/json.h>
#include <httplib.h>
#include <algorithm>

#include "oj_model.hpp"
#include "oj_view.hpp"
#include "../comm/log.hpp"
#include "../comm/util.hpp"

namespace ns_control
{
    using namespace ns_model;
    using namespace ns_log;
    using namespace ns_util;
    using namespace ns_view;
    using namespace httplib;

    // 提供服务的主机
    class Machine
    {
    public:
        Machine()
            : ip(""), port(0), load(0), mtx(nullptr)
        {
        }
        ~Machine()
        {
        }

        // 提升主机负载
        void IncLoad()
        {
            if (mtx)
                mtx->lock();
            ++load;
            if (mtx)
                mtx->unlock();
        }
        // 减少主机负载
        void DecLoad()
        {
            if (mtx)
                mtx->lock();
            --load;
            if (mtx)
                mtx->unlock();
        }
        //清空主机负载
        void ResetLoad()
        {
            if(mtx) mtx->lock();
            load = 0;
            if(mtx) mtx->unlock();
        }

        // 获取主机负载
        uint64_t Load()
        {
            if (mtx)
                mtx->lock();
            uint64_t _load = load;
            if (mtx)
                mtx->unlock();

            return _load;
        }

    public:
        std::string ip;  // 编译服务的ip
        int port;        // 编译服务的端口
        uint64_t load;   // 编译服务的负载数值，用于负载均衡
        std::mutex *mtx; // c++的mutex禁止拷贝的，所以用指针，只拷贝指针
    };

    const std::string service_machine = "./conf/service_machine.conf";

    // 负载均衡模块
    class LoadBlance
    {
    private:
        // 可以提供编译服务的主机
        // 每一台主机都是自己的下标，充当当前主机的id
        std::vector<Machine> machines;
        // 所有在线主机id
        std::vector<int> online;
        // 所有离线主机id
        std::vector<int> offline;
        // 保证LoadBlance它的数据安全 -- 大锁
        std::mutex mtx;

    public:
        LoadBlance()
        {
            assert(LoadConf(service_machine));
            LOG(INFO) << " 加载：" << service_machine << " 成功" << "\n";
        }
        ~LoadBlance()
        {}

    public:
        bool LoadConf(const std::string &machine_conf)
        {
            // 加载配置文件
            std::ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(FATAL) << " 加载：" << machine_conf << " 失败" << "\n";
                return false;
            }

            std::string line;
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens;
                StringUtil::SplitString(line, &tokens, ":");
                if (tokens.size() != 2)
                {
                    LOG(WARNING) << " 切分 " << line << "失败" << "\n";
                    continue;
                }

                Machine m;
                m.ip = tokens[0];
                m.port = atoi(tokens[1].c_str());
                m.load = 0;
                m.mtx = new std::mutex();

                online.push_back(machines.size()); // 注意顺序，下标作为id标识
                machines.push_back(m);
            }

            in.close();

            return true;
        }

        // 两个输出型参数
        // id：输出型参数，选择的主机id
        // m：输出型参数，选择的主机信息
        bool SmartChoice(int *id, Machine **m)
        {
            // 1. 使用选择好的主机（更新该主机的负载）
            // 2. 需要可能离线该主机
            mtx.lock();
            // 负载均衡算法
            // 1.随机数 + hash
            // 2.轮询 + hash
            int online_num = online.size();
            if (online_num == 0)
            {
                mtx.unlock();
                LOG(FATAL) << " 所有编译主机已经离线" << "\n";
                return false;
            }
            // 通过遍历的方式，找到负载最小的主机
            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = machines[online[0]].Load();
            for (int i = 1; i < online_num; i++)
            {
                uint64_t curr_load = machines[online[i]].Load();
                if (min_load > curr_load)
                {
                    min_load = curr_load;
                    *id = online[i];
                    *m = &machines[online[i]];
                }
            }
            mtx.unlock();

            return true;
        }

        void OfflineMachine(int which)
        {  
            mtx.lock();

            for(auto iter = online.begin(); iter != online.end(); iter++)
            {
                if(*iter == which)
                {
                    machines[which].ResetLoad();
                    //要离线的主机已经找到啦
                    online.erase(iter);
                    offline.push_back(which);
                    break; //break的存在，不用考虑迭代器失效问题
                }    
            }

            mtx.unlock();
        }
        void OnlineMachine()
        {
            //当所有主机离线，统一再上线所有主机
            mtx.lock();

            online.insert(online.end(), offline.begin(), offline.end());
            offline.erase(offline.begin(), offline.end());

            mtx.unlock();

            LOG(INFO) << "所有主机又上线了" << "\n";
        }
        //for test
        void ShowMachines()
        {
            mtx.lock();
            LOG(DEBUG) << " 所有在线主机：" << "\n";
            for(auto &iter : online)
            {
                std::cout << iter << " ";
            }
            std::cout << std::endl;
            LOG(DEBUG) << " 所有离线主机：" << "\n";
            for(auto &iter : offline)
            {
                std::cout << iter << " ";
            }
            std::cout << std::endl;
            mtx.unlock();
        }
    };

    // 核心业务逻辑控制器
    class Control
    {
    private:
        //题目
        Model model_;
        View view_;
        LoadBlance load_blance_; // 负载均衡模块
        
        //讨论区
        ArticleIterator article_iter_; // 文章迭代器
        ViewDiscussion view_discussion_; // 讨论区视图

    public:
        Control()
        {
        }
        ~Control()
        {
        }

    public:
        void RecoveryMachine()
        {
            load_blance_.OnlineMachine();
        }

        // 根据题目数据构建网页
        // html：输出型参数
        bool AllQuestions(std::string *html)
        {
            bool ret = true;
            std::vector<struct Question> all;
            if (model_.GetAllQuestions(&all))
            {
                //根据题号升序排序
                std::sort(all.begin(), all.end(), [](const struct Question& a, const struct Question& b)
                {
                    return a.number < b.number;
                });
                // std::cout << "--------" << std::endl;
                // for(const auto&q : all)
                // {
                //     std::cout << q.number << " " << q.title << " " << q.star << " " << q.cpu_limit << " " << q.mem_limit << std::endl;
                // }
                // std::cout << "--------" << std::endl;
                // 获取题目信息成功，将所有的题目数据构建成网页
                view_.AllExpandHtml(all, html);

                // std::cout << *html << std::endl;
            }
            else
            {
                *html = "获取题目信息失败，形成题目列表失败";
                ret = false;
            }
            return ret;
        }
        // 根据题目编号，获取题目内容
        bool Question(const std::string &number, std::string *html)
        {
            bool ret = true;
            struct Question q;
            if (model_.GetOneQuestion(number, &q))
            {
                // 获取指定题目信息成功，将题目数据构建成网页
                view_.OneExpandHtml(q, html);
            }
            else
            {
                *html = "指定题目：" + number + "不存在";
                ret = false;
            }
            return ret;
        }

        // in_json:
        //   code:""
        //   input:""
        void Judge(const std::string &number, const std::string &in_json, std::string *out_json)
        {
            // 0. 根据题目编号，直接拿到对应的题目细节
            struct Question q;
            model_.GetOneQuestion(number, &q);

            // 1. in_json进行反序列化，得到题目的id，得到用户提交源代码，input
            Json::Reader reader;
            Json::Value in_value;
            reader.parse(in_json, in_value);
            std::string code = in_value["code"].asString();

            // 2. 重新拼接用户代码 + 测试用例代码，形成新的代码
            Json::Value compile_value;
            compile_value["input"] = in_value["input"].asString();
            compile_value["code"] = code + q.tail; // 用户代码 + 测试用例
            compile_value["cpu_limit"] = q.cpu_limit;
            compile_value["mem_limit"] = q.mem_limit;

            //std::string compile_string = Json::FastWriter().write(compile_value);
            std::string compile_string;
            Json::FastWriter writer;
            compile_string = writer.write(compile_value);

            // 3. 选择负载最低的主机(差错处理) -- 负载均衡
            // 规则：一直选择，直到主机可用，否则就是全部挂掉
            while (true)
            {
                int id = 0;
                Machine *m = nullptr;
                if (!load_blance_.SmartChoice(&id, &m))
                {
                    break;
                }
                // 4.发起http请求，得到结果
                Client cli(m->ip, m->port);
                m->IncLoad(); // 增加主机负载
                LOG(INFO) << "选择主机成功，主机id：" << id << "详情：" << m->ip << ":" << m->port << "当前主机的负载是：" << m->Load() << "\n";
                //有响应 -- 但不一定成功（看状态码）
                if(auto res = cli.Post("/compile_and_run", compile_string,"application/json; charset=utf-8"))
                {
                    //请求成功
                    // 5. *out_json = 结果json
                    if(res->status == 200)
                    {
                        *out_json = res->body;
                        m->DecLoad(); // 减少主机负载
                        LOG(INFO) << "请求编译和运行服务成功..." << "\n";
                        break;
                    }
                    //否则重新选择主机
                    m->DecLoad(); // 减少主机负载
                }
                //没有响应 -- 可能主机已经离线
                else
                {
                    //请求失败
                    LOG(ERROR) << "当前请求的主机id: " << id << "详情：" << m->ip << ":" << m->port << " 可能已经离线" << "\n";
                    load_blance_.OfflineMachine(id);
                    load_blance_.ShowMachines(); // debug::显示当前主机状态
                }
            }
        }

        // 根据讨论区数据构建网页
        bool AllArticles(std::string *html)
        {
            bool ret = true;
            std::vector<struct Article> all;
            if(article_iter_.GetArticleList(&all))
            {
                //根据访问量降序排序
                std::sort(all.begin(), all.end(), [](const struct Article& a, const struct Article& b)
                {
                    return a.view_count > b.view_count;
                });

                view_discussion_.AllExpandHtml(all, html);
                // //----------------------
                // std::cout << html << std::endl;
                // //----------------------
            }
            else
            {
                *html = "获取讨论区信息失败，形成讨论区列表失败";
                ret = false;
            }
            return ret;
        }

        // 根据文章编号，获取文章内容
        bool OneArticle(uint64_t id, std::string *html)
        {
            bool ret = true;
            struct Article a;
            if(article_iter_.GetOneArticle(id, &a))
            {
                view_discussion_.OneExpandHtml(a, html);
            }
            else
            {
                *html = "指定文章：" + std::to_string(id) + "不存在";
                ret = false;
            }
            return ret;
        }
    };
} // namespace ns_control