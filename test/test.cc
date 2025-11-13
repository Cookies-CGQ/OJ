#include <iostream>
#include <jsoncpp/json/json.h>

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

int main()
{
    Json::Value root;
    root["id"] = 1;
    root["title"] = "Hello World";
    root["content"] = "This is a test article.";
    root["category"] = "Technology";
    root["tags"] = "C++, JSON";
    root["author_id"] = 1;
    root["create_time"] = "2023-01-01 12:00:00";
    root["view_count"] = 100;
    root["reply_count"] = 10;

    Json::Value comments;
    comments.append(Json::Value(1));
    comments.append(Json::Value(2));
    comments.append(Json::Value(3));
    root["comments"] = comments;

    std::string json_str = root.toStyledString();
    std::cout << json_str << std::endl;

    return 0;
}