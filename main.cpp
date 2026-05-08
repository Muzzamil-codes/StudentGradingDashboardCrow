#include <fstream>
#include <sstream>
#include "crow/http_response.h"
#include "crow/json.h"
#define CROW_MAIN
#include "crow.h"

struct Record {
    int id;
    std::string fullname;
    std::string topic;
    int grade;
};

std::vector<Record> load_db() {
    std::vector<Record> records;
    std::ifstream file("data.json");
    if (file.is_open()) {
        std::stringstream buf;
        buf << file.rdbuf();
        auto parsed = crow::json::load(buf.str());
        if (parsed) {
            for (const auto& item : parsed) {
                Record rec;
                rec.id = item["id"].i();
                rec.fullname = item["fullname"].s();
                rec.topic = item["topic"].s();
                rec.grade = item["grade"].i();
                records.push_back(rec);
            }
        }
    }
    return records;
}

void save_db(const std::vector<Record>& records) {
    crow::json::wvalue::list out_list;
    for (const auto& r : records) {
        crow::json::wvalue entry;
        entry["id"] = r.id;
        entry["fullname"] = r.fullname;
        entry["topic"] = r.topic;
        entry["grade"] = r.grade;
        out_list.push_back(std::move(entry));
    }
    std::ofstream file("data.json");
    file << crow::json::wvalue(out_list).dump();
}

int main() {
    crow::SimpleApp app;

    CROW_ROUTE(app, "/").methods(crow::HTTPMethod::Get)([]() {
        crow::mustache::context ctx;
        auto records = load_db();
        crow::json::wvalue::list ctx_list;
        for (const auto& r : records) {
            crow::json::wvalue entry;
            entry["id"] = r.id;
            entry["fullname"] = r.fullname;
            entry["topic"] = r.topic;
            entry["grade"] = r.grade;
            ctx_list.push_back(std::move(entry));
        }
        ctx["records"] = crow::json::wvalue(ctx_list);
        return crow::mustache::load("dashboard.html").render(ctx);
    });

    CROW_ROUTE(app, "/new").methods(crow::HTTPMethod::Get)([]() {
        crow::mustache::context ctx;
        ctx["is_edit"] = false;
        return crow::mustache::load("form.html").render(ctx);
    });

    CROW_ROUTE(app, "/new").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res) {
        auto qs = crow::query_string("?" + req.body);
        Record rec;
        rec.id = std::stoi(qs.get("id") ? qs.get("id") : "0");
        rec.fullname = qs.get("fullname") ? qs.get("fullname") : "";
        rec.topic = qs.get("topic") ? qs.get("topic") : "";
        rec.grade = std::stoi(qs.get("grade") ? qs.get("grade") : "0");

        auto db = load_db();
        db.push_back(rec);
        save_db(db);

        res.code = 303;
        res.add_header("Location", "/");
        res.end();
    });

    CROW_ROUTE(app, "/modify/<int>").methods(crow::HTTPMethod::Get)([](int id) {
        crow::mustache::context ctx;
        auto db = load_db();
        for (const auto& r : db) {
            if (r.id == id) {
                ctx["is_edit"] = true;
                ctx["id"] = r.id;
                ctx["fullname"] = r.fullname;
                ctx["topic"] = r.topic;
                ctx["grade"] = r.grade;
                break;
            }
        }
        return crow::mustache::load("form.html").render(ctx);
    });

    CROW_ROUTE(app, "/modify/<int>").methods(crow::HTTPMethod::Post)([](const crow::request& req, crow::response& res, int prev_id) {
        auto qs = crow::query_string("?" + req.body);
        auto db = load_db();
        for (auto& r : db) {
            if (r.id == prev_id) {
                r.id = std::stoi(qs.get("id") ? qs.get("id") : std::to_string(prev_id));
                r.fullname = qs.get("fullname") ? qs.get("fullname") : "";
                r.topic = qs.get("topic") ? qs.get("topic") : "";
                r.grade = std::stoi(qs.get("grade") ? qs.get("grade") : "0");
                break;
            }
        }
        save_db(db);
        res.code = 303;
        res.add_header("Location", "/");
        res.end();
    });

    CROW_ROUTE(app, "/remove/<int>").methods(crow::HTTPMethod::Post)([](crow::response& res, int target_id) {
        auto db = load_db();
        std::vector<Record> new_db;
        for (const auto& r : db) {
            if (r.id != target_id) new_db.push_back(r);
        }
        save_db(new_db);
        res.code = 303;
        res.add_header("Location", "/");
        res.end();
    });

    app.port(18080).run();
}
