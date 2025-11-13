#pragma once

#include "../comm/log.hpp"
#include "../comm/util.hpp"

#include <iostream>
#include <string>
#include <cassert>
#include <unordered_map>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <stdexcept>
// 根据题目list文件，加载所有的题目信息到内存中
// model：主要用来和数据进行交互，对外提供访问数据的接口

namespace ns_model
{
    using namespace ns_log;
    using namespace ns_util;

    struct Question
    {
        std::string number; // 题目编号，唯一
        std::string title;  // 题目标题
        std::string star;   // 题目难度: 简单 中等 困难
        int cpu_limit;      // 题目cpu时间限制
        int mem_limit;      // 题目内存限制
        std::string desc;   // 题目描述
        std::string header; // 题目预设代码
        std::string tail;   // 题目的测试用例，需要和header拼接，形成完整代码
    };

    const std::string question_list = "./questions/questions.list";
    const std::string question_path = "./questions/";

    class Model
    {
    private:
        // k-v: 题目编号-题目信息
        std::unordered_map<std::string, Question> questions;

    public:
        Model()
        {
            assert(LoadQuestionList(question_list));
        }
        // 加载题目到内存
        bool LoadQuestionList(const std::string &question_list)
        {
            // 加载配置文件：questions/question.list + 题目编号文件
            std::ifstream in(question_list);
            if (!in.is_open())
            {
                LOG(FATAL) << "加载题库失败，请检查是否存在题库文件" << "\n";

                return false;
            }

            std::string line;
            while (getline(in, line))
            {
                std::vector<std::string> tokens;
                StringUtil::SplitString(line, &tokens, " ");

                if (tokens.size() != 5)
                {
                    LOG(WARNING) << "加载部分题目失败，请检查文件格式" << "\n";

                    continue;
                }
                // 填充Question
                Question q;
                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = std::stoi(tokens[3].c_str());
                q.mem_limit = std::stoi(tokens[4].c_str());

                std::string path = question_path;
                path += q.number;
                path += "/";

                FileUtil::ReadFile(path + "desc.txt", &(q.desc), true);
                FileUtil::ReadFile(path + "header.cpp", &(q.header), true);
                FileUtil::ReadFile(path + "tail.cpp", &(q.tail), true);

                // 加入到map中
                questions.insert(std::make_pair(q.number, q));
            }
            LOG(INFO) << "加载题库...成功!" << "\n";

            in.close();

            return true;
        }
        // 获取所有题目
        bool GetAllQuestions(std::vector<Question> *out)
        {
            if (questions.size() == 0)
            {
                LOG(ERROR) << "用户获取题库失败" << "\n";
                return false;
            }
            for (const auto &q : questions)
            {
                out->push_back(q.second);
            }

            return true;
        }
        // 获取指定的一个题目
        bool GetOneQuestion(const std::string &number, Question *q)
        {
            const auto &iter = questions.find(number);
            if (iter == questions.end())
            {
                LOG(ERROR) << "用户获取单个题目失败，题目编号：" << number << "\n";
                return false;
            }
            (*q) = iter->second;
            return true;
        }
        ~Model()
        {
        }
    };

    // 用户登录模块
    using njson = nlohmann::json;

    // 用户实体
    struct User
    {
        std::string username;
        std::string password; // 存储加密后的代码
        std::string email;
        bool remember_me;
        uint64_t id;
        std::string role; // 角色：admin/user
    };
    // 数据访问层：操作users.json文件
    class UserRepository_model
    {
    public:
        const std::string data_file = "./users/users.json";
        // 从文件加载Json数据
        njson load_json()
        {
            std::ifstream file(data_file);
            njson data;
            if (file.is_open())
            {
                try
                {
                    file >> data;
                }
                catch (const njson::parse_error &e)
                {
                    LOG(WARNING) << "JSON parse error: " + std::string(e.what()) << "\n";
                    // 解析失败则重置为空对象
                    data = njson::object();
                }
                file.close();
            }
            else
            {
                // 首次运行，创建初始JSON结构
                data["users"] = njson::array();
                save_json(data);
                LOG(INFO) << "首次运行，创建初始JSON结构" << "\n";
            }

            // 确保"users"字段存在
            if (!data.contains("users") || !data["users"].is_array())
            {
                data["users"] = njson::array();
            }

            // 创建第一个管理员
            if (data["users"].size() == 0)
            {
                njson user_json = {
                    {"username", "admin"},
                    {"password", PasswordEncryption::encrypt_password("admin", "12345678")},
                    {"email", "admin@example.com"},
                    {"remember_me", false},
                    {"id", 1},
                    {"role", "admin"}};
                data["users"].push_back(user_json);
                save_json(data);
                LOG(INFO) << "创建第一个管理员" << "\n";
            }

            return data;
        }
        // 将Json数据写入文件
        void save_json(const njson &data)
        {
            std::ofstream file(data_file, std::ios::trunc);
            if (!file.is_open())
            {
                LOG(ERROR) << "Failed to open users.json for writing" << "\n";
                throw std::runtime_error("Cannot write to data file");
            }
            file << std::setw(4) << data; // 格式化输出（缩进4空格）
            file.close();
        }

    public:
        // 检查用户名/邮箱是否已经存在
        bool exists(const std::string &username, const std::string &email = "")
        {
            njson data = load_json();
            for (const auto &user_json : data["users"])
            {
                if ((!username.empty() && user_json["username"] == username) ||
                    (!email.empty() && user_json["email"] == email))
                {
                    return true;
                }
            }
            return false;
        }
        // 检查用户名是否已经存在
        bool exists_by_name(const std::string &username)
        {
            if (username.empty())
            {
                return false;
            }
            njson data = load_json();
            for (const auto &user_json : data["users"])
            {
                if (!username.empty() && user_json["username"] == username)
                {
                    return true;
                }
            }
            return false;
        }
        // 检查邮箱是否已经存在
        bool exists_by_email(const std::string &email)
        {
            if (email.empty())
            {
                return false;
            }
            njson data = load_json();
            for (const auto &user_json : data["users"])
            {
                if (!email.empty() && user_json["email"] == email)
                {
                    return true;
                }
            }
            return false;
        }
        // 判断是否是管理员
        bool is_admin(const std::string &username)
        {
            if (username.empty())
            {
                return false;
            }
            njson data = load_json();
            for (const auto &user_json : data["users"])
            {
                if (user_json["username"] == username)
                {
                    if (user_json["role"] == "admin")
                    {
                        return true;
                    }
                    break;
                }
            }
            return false;
        }
        // 根据用户名查询用户
        User find_by_username(const std::string &username)
        {
            njson data = load_json();
            for (const auto &user_json : data["users"])
            {
                if (user_json["username"] == username)
                {
                    User user;
                    user.username = user_json["username"];
                    user.email = user_json["email"];
                    user.password = user_json["password"];
                    user.remember_me = user_json.value("remember_me", false);
                    user.id = user_json["id"].get<uint64_t>();
                    user.role = user_json["role"];
                    return user;
                }
            }
            LOG(WARNING) << "User" << username << "not found" << "\n";

            User user;
            user.username = "";
            user.email = "";
            user.password = "";
            user.remember_me = false;
            user.id = 0;
            user.role = "";
            return user;
        }
        // 根据邮箱查询用户
        User find_by_email(const std::string &email)
        {
            njson data = load_json();
            for (const auto &user_json : data["users"])
            {
                if (user_json["email"] == email)
                {
                    User user;
                    user.username = user_json["username"];
                    user.email = user_json["email"];
                    user.password = user_json["password"];
                    user.remember_me = user_json.value("remember_me", false);
                    user.id = user_json["id"].get<uint64_t>();
                    user.role = user_json["role"];
                    return user;
                }
            }
            LOG(WARNING) << "User" << email << "not found" << "\n";

            User user;
            user.username = "";
            user.email = "";
            user.password = "";
            user.remember_me = false;
            user.id = 0;
            user.role = "";
            return user;
        }

        // 新增用户
        bool create(const User &user, bool is_admin = false)
        {
            // 先检查用户名/邮箱是否已存在
            if (exists(user.username, user.email))
            {
                LOG(WARNING) << "User " << user.username << " or email " << user.email << " already exists" << "\n";
                return false;
            }

            njson data = load_json();
            // 将 User 转换为 JSON
            njson user_json = {
                {"username", user.username},
                {"email", user.email},
                {"password", user.password},
                {"remember_me", user.remember_me},
                {"id", user.id},
                {"role", is_admin ? "admin" : "user"}};
            data["users"].push_back(user_json);
            save_json(data);

            LOG(INFO) << "Created user: " << user.username << "\n";
            return true;
        }

        // 获取唯一递增id
        uint64_t get_next_id()
        {
            njson data = load_json();
            uint64_t next_id = 1;
            if (!data["users"].empty())
            {
                next_id = data["users"].back()["id"].get<uint64_t>() + 1;
            }
            return next_id;
        }
    };

    // 登录与注册逻辑
    class Authentication_model
    {
    private:
        // 数据读取
        UserRepository_model repo;

    public:
        // 登录：返回（成功 / 失败， 消息）
        std::pair<bool, std::string> login(const std::string &username_or_email, const std::string &password, bool remember_me)
        {
            try
            {
                User user;
                // 先尝试按用户名查询
                if (repo.exists_by_name(username_or_email))
                {
                    user = repo.find_by_username(username_or_email);
                }
                else
                {
                    // 若用户名不存在，检查是否为邮箱（遍历所有用户匹配邮箱）
                    if (repo.exists_by_email(username_or_email))
                    {
                        user = repo.find_by_email(username_or_email);
                    }
                    else
                    {
                        // log("WARN", "Login failed: User " + username_or_email + " not found");
                        LOG(WARNING) << "Login failed User " + username_or_email + " not founed" << "\n";
                        return {false, "用户名或密码错误"};
                    }
                }

                // 验证密码（加密输入密码后与存储的密码对比）
                std::string encrypted_input = PasswordEncryption::encrypt_password(user.username, password);
                if (encrypted_input != user.password)
                {
                    LOG(WARNING) << "Login failed: Wrong password for " + user.username << "\n";
                    return {false, "用户名或密码错误"};
                }

                // 登录成功：记录日志
                LOG(INFO) << "User " + user.username + " logged in (remember_me: " + std::to_string(remember_me) + ")" << "\n";
                return {true, "登录成功"};
            }
            catch (const std::exception &e)
            {
                LOG(ERROR) << "Login error: " + std::string(e.what()) << "\n";
                return {false, "登录失败，请重试"};
            }
        }
        // 注册：返回（成功 / 失败， 消息）
        std::pair<bool, std::string> register_user(const std::string &username, const std::string &email, const std::string &password)
        {
            // 简单参数校验
            if (username.empty() || email.empty() || password.empty())
            {
                return {false, "用户名、邮箱和密码不能为空"};
            }
            if (password.size() < 6)
            {
                return {false, "密码长度不能少于6位"};
            }

            // 检查用户名/邮箱是否已存在
            if (repo.exists(username))
            {
                return {false, "用户名已被占用"};
            }
            if (repo.exists("", email))
            {
                return {false, "邮箱已被注册"};
            }

            // 加密密码并创建用户
            User user;
            user.username = username;
            user.email = email;
            user.password = PasswordEncryption::encrypt_password(username, password); // 加密密码
            user.remember_me = false;
            user.id = repo.get_next_id();
            user.role = "user";

            bool success = repo.create(user);
            if (success)
            {
                return {true, "注册成功，请登录"};
            }
            else
            {
                return {false, "注册失败，请重试"};
            }
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // 评论结构体
    struct Comment
    {
        uint64_t id;             // 评论id
        uint64_t article_id;     // 文章id
        uint64_t author_id;      // 作者
        std::string content;     // 内容
        std::string create_time; // 创建时间
    };

    // 文章结构体
    struct Article
    {
        uint64_t id = -1;               // 文章id
        std::string title;             // 标题
        std::string content;           // 内容
        std::string category;          // 类别
        std::string tags;              // 标签
        uint64_t author_id;            // 作者
        std::string create_time;       // 创建时间
        uint64_t view_count;           // 阅读数
        uint64_t reply_count;          // 评论数
        std::vector<Comment> comments; // 评论列表
    };

    class ArticleAll
    {
    private:
        const std::string all_path = "./discussion/all.json";

    public:
        uint64_t idx;                 // 文章id的索引--用于创建文章时分配id，从1开始，一直递增
        uint64_t num;                 // 文章数量
        std::vector<uint64_t> art_id; // 当前存在的文章的id
        std::mutex *mtx;              // 互斥锁

        // JOSN:
        //  {
        //      "idx": 1,
        //      "num": 0,
        //      "art_id": []
        //  }

    public:
        ArticleAll()
            : idx(0), num(0), art_id(), mtx(new std::mutex())
        {
            // 如果all.json为空，就会保持上面初始化列表
            // 如果all.json不为空，就从文件中加载数据到内存
            load_data();
        }

        void load_data()
        {
            // 从文件中加载数据到内存
            std::ifstream file(all_path);
            if (!file.is_open())
            {
                LOG(ERROR) << "ArticleAll load_data: open file failed" << "\n";
                return;
            }
            Json::Value root;
            Json::Reader reader; // JSON解析器
            if (!reader.parse(file, root))
            {
                std::string errorMessage = reader.getFormattedErrorMessages();
                LOG(ERROR) << "ArticleAll load_data: parse json failed. Error: " << errorMessage << "\n";
                return;
            }
            // 解析成功
            idx = root["idx"].asUInt64();
            num = root["num"].asUInt64();
            for (auto it = root["art_id"].begin(); it != root["art_id"].end(); ++it)
            {
                art_id.push_back(it->asUInt64());
            }
            file.close();
        }

        void save_data()
        {
            // 保存数据到文件
            std::ofstream file(all_path);
            if (!file.is_open())
            {
                LOG(ERROR) << "ArticleAll save_data: open file failed" << "\n";
                return;
            }
            Json::Value root;
            root["idx"] = idx;
            root["num"] = num;
            Json::Value art_id_json(Json::arrayValue);
            for (auto it = art_id.begin(); it != art_id.end(); ++it)
            {
                art_id_json.append(*it);
            }
            root["art_id"] = art_id_json;
            Json::StyledWriter writer; // JSON输出器
            file << writer.write(root);
            file.close();
            LOG(INFO) << "ArticleAll save_data: save data success" << "\n";
        }

        //获取id
        uint64_t GetNextId()
        {
            // 当有新文章加入时，更新idx
            mtx->lock();
            uint64_t id = ++idx;
            mtx->unlock();
            return id;
        }

        // 创建文章
        bool NewArticle(uint64_t id)
        {
            mtx->lock();
            ++num;
            art_id.push_back(id);
            save_data();
            mtx->unlock();
            return true;
        }

        // 删除文章
        bool DeleteArticle(uint64_t id)
        {
            mtx->lock();
            for (auto it = art_id.begin(); it != art_id.end(); ++it)
            {
                if (*it == id)
                {
                    art_id.erase(it);
                    --num;
                    save_data();
                    break;
                }
            }
            mtx->unlock();

            return true;
        }
    };

    // 讨论区 -- 数据访问层
    class DiscussionRepository
    {
    public:
        const std::string data_path = "./discussion/discussions/";
        // map映射，文章id:文章
        std::unordered_map<uint64_t, Article> articles;

    public:
        DiscussionRepository()
        {
            load_data();
        }

        // 从文件加载Json数据到内存
        bool load_data()
        {
            // 遍历目录，加载所有json文件
            for (const auto &entry : std::filesystem::directory_iterator(data_path))
            {
                if (entry.path().extension() != ".json")
                {
                    continue;
                }
                // 解析json文件
                std::ifstream file(entry.path());
                if (!file.is_open())
                {
                    LOG(ERROR) << "DiscussionRepository load_data: open file failed" << "\n";
                    return false;
                }
                Json::Value root;
                Json::Reader reader; // JSON解析器
                if (!reader.parse(file, root))
                {
                    std::string errorMessage = reader.getFormattedErrorMessages();
                    LOG(ERROR) << "DiscussionRepository load_data: parse json failed. Error: " << errorMessage << "\n";
                    return false;
                }
                // 解析成功
                uint64_t id = root["id"].asUInt64();
                Article article;
                article.id = id;
                article.title = root["title"].asString();
                article.content = root["content"].asString();
                article.category = root["category"].asString();
                article.tags = root["tags"].asString();
                article.author_id = root["author_id"].asUInt64();
                article.create_time = root["create_time"].asString();
                article.view_count = root["view_count"].asUInt64();
                article.reply_count = root["reply_count"].asUInt64();
                //读取评论
                Json::Value commentsArray = root["comments"];
                if(commentsArray.isArray())
                {
                    for(const auto& commentJson : commentsArray)
                    {
                        Comment comment;
                        comment.id = commentJson["id"].asUInt64();
                        comment.content = commentJson["content"].asString();
                        comment.author_id = commentJson["author_id"].asUInt64();
                        comment.article_id = commentJson["article_id"].asUInt64();
                        comment.create_time = commentJson["create_time"].asString();
                        article.comments.push_back(comment);
                    }
                }

                articles[id] = article;
                file.close();
            }
            return true;
        }

        // 保存内存数据到文件
        // 1、创建新文章：创建文件 -> 写入数据
        // 2、更新文章数据：找到文件1 -> 写入数据
        bool save_article(const Article &article)
        {
            std::string file_name = data_path + std::to_string(article.id) + ".json";
            std::ofstream file(file_name);
            if (!file.is_open())
            {
                LOG(ERROR) << "DiscussionRepository newArticle: open file failed" << "\n";
                return false;
            }
            Json::Value root;
            root["id"] = article.id;
            root["title"] = article.title;
            root["content"] = article.content;
            root["category"] = article.category;
            root["tags"] = article.tags;
            root["author_id"] = article.author_id;
            root["create_time"] = article.create_time;
            root["view_count"] = article.view_count;
            root["reply_count"] = article.reply_count;
            Json::StyledWriter writer; // JSON输出器
            // 2、写入数据
            file << writer.write(root);
            file.close();
            return true;
        }

        // 3、删除文章：找到文件 -> 删除文件
        bool delete_article(uint64_t id)
        {
            std::string file_name = data_path + std::to_string(id) + ".json";
            std::remove(file_name.c_str());
            return true;
        }
    };

    class ArticleIterator
    {
    public:
        DiscussionRepository *repo;
        ArticleAll *all;

    public:
        ArticleIterator()
            : repo(new DiscussionRepository()), all(new ArticleAll())
        {
        }

        ~ArticleIterator()
        {
            delete repo;
            delete all;
        }

        // 用于返回给v模块显示
        // 列表显示-输出型参数
        bool GetArticleList(std::vector<Article> *articles)
        {
            // 遍历内存中的文章，输出到articles中
            for (auto it = all->art_id.begin(); it != all->art_id.end(); ++it)
            {
                uint64_t id = *it;
                Article article = repo->articles[id];
                articles->push_back(article);
            }
            return true;
        }
        // 单篇文章显示
        bool GetOneArticle(uint64_t id, Article *article)
        {
            // 从内存中找到文章，输出到article中
            if (repo->articles.find(id) == repo->articles.end())
            {
                return false;
            }
            *article = repo->articles[id];
            return true;
        }

        // 文章的增删改功能
        // 创建文章
        bool NewArticle(Article &article)
        {
            // 1、分配id
            uint64_t id = all->GetNextId();
            // 2、保存数据到文件
            article.id = id;
            bool success = repo->save_article(article);
            if (!success)
            {
                LOG(ERROR) << "DiscussionRepository newArticle: save data failed" << "\n";
                return false;
            }
            // 3、更新内存数据
            repo->articles[id] = article;
            // 4、更新all
            all->NewArticle(id);
            
            return true;
        }
        // 更新文章
        bool UpdateArticle(const Article &article)
        {
            if (repo->articles.find(article.id) == repo->articles.end())
            {
                return false;
            }
            bool success = repo->save_article(article);
            if (!success)
            {
                return false;
            }
            // 2、更新内存数据
            repo->articles[article.id] = article;

            return true;
        }
        // 删除文章
        bool DeleteArticle(uint64_t id)
        {
            if (repo->articles.find(id) == repo->articles.end())
            {
                return false;
            }
            bool success = repo->delete_article(id);
            if (!success)
            {
                return false;
            }
            // 3、更新内存数据
            repo->articles.erase(id);
            // 4、更新all
            all->DeleteArticle(id);
            
            return true;
        }
    };
}