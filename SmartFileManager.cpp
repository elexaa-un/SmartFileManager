#include <windows.h>        // 用于 Windows API，例如控制台代码页设置（本代码没用 SetConsoleOutputCP，可保留）
#include <iostream>         // 标准输入输出
#include <filesystem>       // C++17 文件系统库，用于操作路径、文件和目录
#include <string>           // std::string / std::wstring
#include <stdexcept>        // 异常处理
#include <map>              // std::map 容器
#include <vector>           // std::vector 容器
#include <io.h>             // _setmode
#include <fcntl.h>          // _O_U16TEXT

namespace fs = std::filesystem; // 给 std::filesystem 起个别名 fs，方便书写

int main() {
    // -------------------------------
    // 设置 wcout 支持 UTF-16 输出
    // -------------------------------
    _setmode(_fileno(stdout), _O_U16TEXT);
    // Windows 控制台默认不支持宽字符输出，_setmode 将 stdout 设置为 UTF-16 模式
    // 这样可以正确打印中文文件名和路径

    // -------------------------------
    // 要分类的文件夹路径
    // -------------------------------
    const std::wstring dir = L"{yourpath}";
    // 使用 std::wstring 存储 Unicode 路径，避免中文路径乱码
    // dir 即为你想整理的目录

    // -------------------------------
    // 分类容器：扩展名 -> 文件路径列表
    // -------------------------------
    std::map<std::wstring, std::vector<std::wstring>> file_categories;
    // key: 扩展名，例如 L".txt"、L".jpg"
    // value: 对应扩展名的所有文件路径列表

    try {
        // -------------------------------
        // 遍历目录（不递归子目录）
        // -------------------------------
        for (const auto& entry : fs::directory_iterator(dir)) {
            // 只遍历当前目录，不进入子文件夹

            if(fs::is_regular_file(entry.status())) {
                // 过滤掉目录，只处理普通文件

                std::wstring wpath = entry.path().wstring();        // 完整文件路径
                std::wstring ext = entry.path().extension().wstring(); // 文件扩展名

                file_categories[ext].push_back(wpath); // 按扩展名分类
            }
        }

        // -------------------------------
        // 遍历分类结果
        // -------------------------------
        for(const auto& [ext, files] : file_categories) {
            // -------------------------------
            // 根据扩展名确定目标文件夹
            // -------------------------------
            // 如果没有扩展名，放到 "no_extension" 文件夹
            std::wstring folder_name = ext.empty() ? L"no_extension" : ext.substr(1); // 去掉点

            // 拼接目标文件夹路径
            fs::path target_folder = fs::path(dir) / fs::path(folder_name);

            // 如果目标文件夹不存在，创建它
            if(!fs::exists(target_folder)) {
                fs::create_directory(target_folder);
            }

            // -------------------------------
            // 移动分类文件到目标文件夹
            // -------------------------------
            for(auto& file : files) {
                // 拼接目标文件路径：目标文件夹 + 原文件名
                fs::path target_path = target_folder / fs::path(file).filename();

                try {
                    fs::rename(file, target_path); // 移动文件
                    // 如果目标路径已存在，会抛异常
                } catch (const std::exception& e) {
                    std::wcerr << L"移动失败: " << file 
                               << L" -> " << target_path 
                               << L" 错误: " << e.what() << L"\n";
                }
            }
        }

    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }

    std::wcout << L"分类完成！\n"; // 完成提示
    return 0;
}
