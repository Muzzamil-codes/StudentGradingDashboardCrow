#include <fstream>
#include <sstream>
#include "crow/http_response.h"
#include "crow/json.h"
#include <optional>

#define CROW_MAIN

#include "crow.h"

crow::json::wvalue error2json(const std::string &errstring) {
  crow::json::wvalue r;
  r["error"] = errstring;
  return r;
}

struct Student {
    int roll_no;
    std::string name;
    std::string project_title;
    int marks;
};

// Helper function to read students
std::vector<Student> read_students() {
    std::vector<Student> students;
    std::ifstream file("students.json");
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        auto parsed = crow::json::load(buffer.str());
        if (parsed) {
            for (const auto& item : parsed) {
                Student s;
                s.roll_no = item["roll_no"].i();
                s.name = item["name"].s();
                s.project_title = item["project_title"].s();
                s.marks = item["marks"].i();
                students.push_back(s);
            }
        }
    }
    return students;
}

// Helper function to write students
void write_students(const std::vector<Student>& students) {
    crow::json::wvalue::list l;
    for (const auto& s : students) {
        crow::json::wvalue w;
        w["roll_no"] = s.roll_no;
        w["name"] = s.name;
        w["project_title"] = s.project_title;
        w["marks"] = s.marks;
        l.push_back(std::move(w));
    }
    crow::json::wvalue root(l);
    std::ofstream file("students.json");
    file << root.dump();
}

int main() {
  crow::SimpleApp app;

  CROW_ROUTE(app, "/").methods(crow::HTTPMethod::Get)
      ([]() {
        crow::mustache::context ctx;
        auto students = read_students();
        crow::json::wvalue::list l;
        for (const auto& s : students) {
            crow::json::wvalue w;
            w["roll_no"] = s.roll_no;
            w["name"] = s.name;
            w["project_title"] = s.project_title;
            w["marks"] = s.marks;
            l.push_back(std::move(w));
        }
        ctx["students"] = crow::json::wvalue(l);
        return crow::mustache::load("dashboard.html").render(ctx);
      });

  CROW_ROUTE(app, "/addstudent").methods(crow::HTTPMethod::Get)
      ([]() {
        crow::mustache::context ctx;
        ctx["is_edit"] = false;
        return crow::mustache::load("form.html").render(ctx);
      });

  CROW_ROUTE(app, "/addstudent").methods(crow::HTTPMethod::Post)
      ([](const crow::request& req, crow::response& res) {
        auto params = crow::query_string("?" + req.body);
        int roll_no = std::stoi(params.get("roll_no") ? params.get("roll_no") : "0");
        std::string name = params.get("name") ? params.get("name") : "";
        std::string project_title = params.get("project_title") ? params.get("project_title") : "";
        int marks = std::stoi(params.get("marks") ? params.get("marks") : "0");

        auto students = read_students();
        Student new_s;
        new_s.roll_no = roll_no;
        new_s.name = name;
        new_s.project_title = project_title;
        new_s.marks = marks;
        students.push_back(new_s);
        write_students(students);

        res.code = 303;
        res.add_header("Location", "/");
        res.end();
      });

  CROW_ROUTE(app, "/editstudent/<int>").methods(crow::HTTPMethod::Get)
      ([](int roll_no) {
        crow::mustache::context ctx;
        auto students = read_students();
        for (const auto& s : students) {
            if (s.roll_no == roll_no) {
                ctx["is_edit"] = true;
                ctx["roll_no"] = roll_no;
                ctx["name"] = s.name;
                ctx["project_title"] = s.project_title;
                ctx["marks"] = s.marks;
                break;
            }
        }
        return crow::mustache::load("form.html").render(ctx);
      });

  CROW_ROUTE(app, "/editstudent/<int>").methods(crow::HTTPMethod::Post)
      ([](const crow::request& req, crow::response& res, int roll_no) {
        auto params = crow::query_string("?" + req.body);
        int new_roll_no = std::stoi(params.get("roll_no") ? params.get("roll_no") : std::to_string(roll_no));
        std::string name = params.get("name") ? params.get("name") : "";
        std::string project_title = params.get("project_title") ? params.get("project_title") : "";
        int marks = std::stoi(params.get("marks") ? params.get("marks") : "0");

        auto students = read_students();
        for (auto& s : students) {
            if (s.roll_no == roll_no) {
                s.roll_no = new_roll_no;
                s.name = name;
                s.project_title = project_title;
                s.marks = marks;
                break;
            }
        }
        write_students(students);

        res.code = 303;
        res.add_header("Location", "/");
        res.end();
      });

  CROW_ROUTE(app, "/deletestudent/<int>").methods(crow::HTTPMethod::Post)
      ([](crow::response& res, int roll_no) {
        auto students = read_students();
        std::vector<Student> new_students;
        for (const auto& s : students) {
            if (s.roll_no != roll_no) {
                new_students.push_back(s);
            }
        }
        write_students(new_students);

        res.code = 303;
        res.add_header("Location", "/");
        res.end();
      });

  app.port(18080).run();

}
