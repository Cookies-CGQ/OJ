#pragma once

#include <iostream>
#include <string>
#include <ctemplate/template.h>

#include "oj_model.hpp"

namespace ns_view
{
    using namespace ns_model;

    const std::string template_path = "./template_html/";

    class View
    {
    public:
        View()
        {
        }
        ~View()
        {
        }

    public:
        // 根据题目数据构建网页
        // html：输出型参数
        void AllExpandHtml(const std::vector<struct Question> &questions, std::string *html)
        {
            // 题目列表：
            //   题目的编号 题目的标题 题目的难度
            //   使用表格显示

            // 形成路径
            std::string src_html = template_path + "all_questions.html";

            // std::cout << "--------" << std::endl;
            // for(const auto &q: questions)
            // {
            //     std::cout << q.number << " " << q.title << " " << q.star << std::endl;
            // }
            // std::cout << "--------" << std::endl;

            // 形成数据典
            ctemplate::TemplateDictionary root("all_questions");
            for (const auto &q : questions)
            {
                // std::cout << "--------------" << std::endl;
                // std::cout << q.number << " " << q.title << " " << q.star << std::endl;
                // std::cout << "--------------" << std::endl;
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("question_list");
                sub->SetValue("number", q.number);
                sub->SetValue("title", q.title);
                sub->SetValue("star", q.star);
            }

            // 获取被渲染的html
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);

            // 执行渲染
            if (!tpl->Expand(html, &root))
            {
                std::cout << "Expand failed" << std::endl;
                return;
            }

            // std::cout << *html << std::endl;
        }
        // 根据题目数据构建网页
        // html：输出型参数
        void OneExpandHtml(const struct Question &q, std::string *html)
        {
            // 形成路径
            std::string src_html = template_path + "one_question.html";

            // 创建数据典
            ctemplate::TemplateDictionary root("one_question");
            root.SetValue("number", q.number);
            root.SetValue("title", q.title);
            root.SetValue("star", q.star);
            root.SetValue("desc", q.desc);
            root.SetValue("pre_code", q.header);

            // 获取被渲染的html
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);

            // 执行渲染
            if (!tpl->Expand(html, &root))
            {
                std::cout << "Expand failed" << std::endl;
                return;
            }
        }
    };

    class ViewDiscussion
    {
    public:
        ViewDiscussion()
        {
        }
        ~ViewDiscussion()
        {
        }

    public:
        // 根据讨论区数据构建网页
        // html：输出型参数
        void AllExpandHtml(const std::vector<struct Article> &articles, std::string *html)
        {
            std::string src_html = template_path + "all_discussion.html";

            ctemplate::TemplateDictionary root("all_discussion");
            for (const auto &a : articles)
            {
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("article_list");
                sub->SetValue("id", std::to_string(a.id));
                sub->SetValue("title", a.title);
                sub->SetValue("content", a.content);
                sub->SetValue("category", a.category);
                sub->SetValue("tags", a.tags);
                sub->SetValue("author_id", std::to_string(a.author_id));
                sub->SetValue("create_time", a.create_time);
                sub->SetValue("view_count", std::to_string(a.view_count));
                sub->SetValue("reply_count", std::to_string(a.reply_count));
            }

            // //----------------------
            // std::cout << src_html << std::endl;
            // //----------------------

            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);

            if (!tpl->Expand(html, &root))
            {
                std::cout << "Expand failed" << std::endl;
                return;
            }
        }

        void OneExpandHtml(const struct Article &article, std::string *html)
        {
            // 形成路径
            std::string src_html = template_path + "one_discussion.html";

            ctemplate::TemplateDictionary root("one_discussion");
            root.SetValue("id", std::to_string(article.id));
            root.SetValue("title", article.title);
            root.SetValue("content", article.content);
            root.SetValue("category", article.category);
            root.SetValue("tags", article.tags);
            root.SetValue("author_id", std::to_string(article.author_id));
            root.SetValue("create_time", article.create_time);
            root.SetValue("view_count", std::to_string(article.view_count));
            root.SetValue("reply_count", std::to_string(article.reply_count));
            for (const auto &c : article.comments)
            {
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("comment_list");
                sub->SetValue("id", std::to_string(c.id));
                sub->SetValue("article_id", std::to_string(c.article_id));
                sub->SetValue("author_id", std::to_string(c.author_id));
                sub->SetValue("content", c.content);
                sub->SetValue("create_time", c.create_time);
            }

            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            if (!tpl->Expand(html, &root))
            {
                std::cout << "Expand failed" << std::endl;
                return;
            }
        }
    };
}