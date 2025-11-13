#include "compile_run.hpp"
#include <httplib.h>

using namespace ns_compile_and_run;
using namespace httplib;

void Usage(std::string proc)
{
    std::cerr << "Usage: " << "\n\t" << proc << " port" << std::endl;
}

//./compile_server port
int main(int argc, char *argv[])
{
    if(argc != 2)
    {
        Usage(argv[0]);
        return 1;
    }

    Server svr;

    // oj_server模块通过http发送给compile_server模块进行编译得到结果并返回回去
    svr.Post("/compile_and_run", [](const Request &req, Response &res){
        std::string in_json = req.body;
        std::string out_json;
        if(!in_json.empty())
        {
            CompileAndRun::Start(in_json, &out_json);
            res.set_content(out_json, "application/json; charset=utf-8");
        }
    }); 

    svr.listen("0.0.0.0", atoi(argv[1]));

    return 0;
}
