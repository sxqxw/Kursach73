// Run against a fresh local training server. No external test framework.
#include "../src/lib/httplib.h"
#include <iostream>
#include <regex>
#include <stdexcept>
#include <string>
#include <chrono>
#include <cstdlib>

int main(int argc, char** argv) {
    int passed=0, failed=0;
    try {
        int port=argc>1?std::stoi(argv[1]):8080;
        if(port<1||port>65535) throw std::runtime_error("Invalid port");
        httplib::Client cli("127.0.0.1",port);
        cli.set_connection_timeout(5,0);
        cli.set_read_timeout(10,0);
        const std::string api="/api/v1.1";
        const std::string user="probe"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
        const std::string pw="ProbePass123", np="ProbePass456";
        const std::string calc=api+"/works/calc-individual", hist=api+"/works/history-individual";
        const std::string body=R"({"price":100000,"lifetime":5,"running":10000,"repairs":5000,"hours":2000,"income":50000})";
        auto headers=[](const std::string& token){return token.empty()?httplib::Headers{}:httplib::Headers{{"Authorization","Bearer "+token}};};
        auto check=[&](const std::string& name, const httplib::Result& r, int code, const std::string& part=""){
            bool ok=r && r->status==code && (part.empty()||r->body.find(part)!=std::string::npos);
            std::cout<<(ok?"PASS":"FAIL")<<" | "<<name<<" | expected "<<code<<" got "<<(r?std::to_string(r->status):"connection error")<<'\n';
            if(ok) ++passed; else ++failed;
        };
        auto login_body=[](const std::string& u,const std::string& p){return "{\"username\":\""+u+"\",\"password\":\""+p+"\"}";};
        auto login=[&](const std::string& u,const std::string& p){
            auto r=cli.Post(api+"/auth/login",login_body(u,p),"application/json");
            check("login "+u,r,200,"\"token\"");
            std::smatch m; static const std::regex t(R"rx("token"\s*:\s*"([^"]+)")rx");
            if(!r||!std::regex_search(r->body,m,t)) throw std::runtime_error("Cannot obtain token");
            return m[1].str();
        };
        auto get=[&](const std::string& p,const std::string& t=""){return cli.Get(p,headers(t));};
        auto post=[&](const std::string& p,const std::string& b,const std::string& t=""){return cli.Post(p,headers(t),b,"application/json");};
        auto put=[&](const std::string& p,const std::string& b,const std::string& t=""){return cli.Put(p,headers(t),b,"application/json");};
        auto del=[&](const std::string& b,const std::string& t=""){return cli.Delete(api+"/auth/users",headers(t),b,"application/json");};
        auto target=[](const std::string& u){return "{\"username\":\""+u+"\"}";};
        auto password=[](const std::string& u,const std::string& p){return "{\"username\":\""+u+"\",\"new_password\":\""+p+"\"}";};
        auto number=[](const httplib::Result& r,const std::string& field){
            if(!r) throw std::runtime_error("Missing counter response");
            std::regex pat("\""+field+"\"\\s*:\\s*([0-9]+)");
            std::smatch m; if(!std::regex_search(r->body,m,pat)) throw std::runtime_error("Missing counter "+field);
            return std::stoll(m[1].str());
        };
        auto condition=[&](const std::string& name,bool ok){std::cout<<(ok?"PASS":"FAIL")<<" | "<<name<<'\n';if(ok)++passed;else ++failed;};

        check("health",get("/health"),200,"\"ok\"");
        check("frontend",get("/"),200,"Калькулятор стоимости владения оборудованием");
        check("public counters",get(api+"/counters"),200,"successful_calculations");
        check("public history",get(api+"/history"),200);
        check("guest profile",get(api+"/auth/profile"),401);
        check("guest users",get(api+"/auth/users"),401);
        check("guest stats",get(api+"/admin/stats"),401);
        check("guest system tests",get(api+"/admin/run-tests"),401);
        check("guest variant tests",get(api+"/admin/run-tests-individual"),401);
        check("guest calc",post(calc,body),401);
        check("guest history",get(hist),401);
        check("guest refresh",post(api+"/auth/refresh","{}"),401);
        check("guest logout",post(api+"/auth/logout","{}"),401);
        check("guest password",put(api+"/auth/users/password",password(user,np)),401);
        check("guest delete",del(target(user)),401);
        check("registration",post(api+"/auth/register",login_body(user,pw)),200);
        check("duplicate",post(api+"/auth/register",login_body(user,pw)),409);
        check("invalid registration",post(api+"/auth/register",R"({"username":"","password":"a"})"),400);
        check("bad password",post(api+"/auth/login",login_body(user,"wrong")),401);
        auto u=login(user,pw), a=login("admin1","admin1"), o=login("owner1","owner1");
        check("profile",get(api+"/auth/profile",u),200,user);
        check("refresh",post(api+"/auth/refresh","{}",u),200);
        check("user cannot list",get(api+"/auth/users",u),403);
        check("admin list",get(api+"/auth/users",a),200,user);
        check("owner list",get(api+"/auth/users",o),200,user);
        check("user cannot logs",get(api+"/admin/stats",u),403);
        check("admin logs",get(api+"/admin/stats",a),200,"datetime");
        check("user system tests denied",get(api+"/admin/run-tests",u),403);
        check("admin system tests",get(api+"/admin/run-tests",a),200,"\"failed\":0");
        check("owner system tests",get(api+"/admin/run-tests",o),200,"\"failed\":0");
        check("user variant tests denied",get(api+"/admin/run-tests-individual",u),403);
        check("admin variant tests",get(api+"/admin/run-tests-individual",a),200,"\"passed\":12");
        check("owner variant tests",get(api+"/admin/run-tests-individual",o),200,"\"failed\":0");
        check("user cannot change admin",put(api+"/auth/users/password",password("admin1",np),u),403);
        check("admin cannot change owner",put(api+"/auth/users/password",password("owner1",np),a),403);
        check("user cannot delete",del(target("admin1"),u),403);
        check("owner protected",del(target("owner1"),o),400);
        check("missing target",del(target(user+"missing"),a),404);
        check("missing password target",put(api+"/auth/users/password",password(user+"missing",np),a),404);
        auto counters=get(api+"/counters");
        auto result=post(calc,body,u);
        check("variant calculation",result,200,"Годовая стоимость владения: 35000.00");
        condition("hourly, payback and lifecycle",result && result->body.find("17.50 руб./ч")!=std::string::npos && result->body.find("2.86 лет")!=std::string::npos && result->body.find("175000.00 руб.")!=std::string::npos);
        auto h=get(hist,u);
        check("saved personal history",h,200,"35000.00");
        check("other account sees empty history",get(hist,a),200,"[]");
        check("frontend script",get("/app.js"),200,"works/calc-individual");
        check("statistical calculation",post(api+"/works/calc",R"({"data":[1,2,3,4,5]})",u),200,"\"mean\":3");
        check("statistical history",get(api+"/works/history",u),200,"\"mean\":3");
        check("invalid statistics",post(api+"/works/calc",R"({"data":[1,]})",u),400,"error");
        check("invalid variant",post(calc,R"({"price":100000,"lifetime":5,"running":10000,"repairs":5000,"hours":0})",u),400,"error");
        auto h2=get(hist,u);
        condition("invalid calculation not saved; histories separated",h&&h2&&h->body==h2->body);
        auto counts2=get(api+"/counters");
        condition("success counter +2",number(counts2,"successful_calculations")==number(counters,"successful_calculations")+2);
        condition("validation counter +2",number(counts2,"failed_validations")==number(counters,"failed_validations")+2);
        check("admin change ordinary user password",put(api+"/auth/users/password",password(user,np),a),200);
        check("old session revoked",get(api+"/auth/profile",u),401);
        u=login(user,np);
        check("self password change",put(api+"/auth/users/password",password(user,pw),u),200);
        u=login(user,pw);
        check("logout",post(api+"/auth/logout","{}",u),200);
        check("revoked session",get(api+"/auth/profile",u),401);
        check("admin delete ordinary user",del(target(user),a),200);
        check("deleted user cannot log in",post(api+"/auth/login",login_body(user,pw)),401);
        check("unknown path",get("/missing-test-route"),404);
    } catch (const std::exception& e) {std::cerr<<"FATAL | "<<e.what()<<'\n';++failed;}
    std::cout<<"SUMMARY | "<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
