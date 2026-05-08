# 1. Setup
cmake_minimum_required(VERSION 3.15)
project(StudentDashboard CXX)

# Force C++17 (Modern C++ is required for Crow)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 2. Find the library you installed via Homebrew
find_package(Crow REQUIRED)

# 3. Create the executable file from your source code
add_executable(dashboard main.cpp)

# 4. Link Crow to your new executable
target_link_libraries(dashboard PRIVATE Crow::Crow)