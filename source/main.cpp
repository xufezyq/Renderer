#include "Renderer.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    unsigned width = 1920;
    unsigned height = 1080;
    std::string scene_file_path = "scenes/cornell_box_color_bleeding.xml";
    constexpr bool enable_ssaa = true;
    constexpr unsigned ssaa_samples_per_axis = 4;
    constexpr unsigned indirect_samples = 64; // 设为 0 时只计算直接光照。
    constexpr unsigned roulette_start_bounce = 4; // 从第几次反弹起使用俄罗斯轮盘。

    try
    {
        if (argc == 2)
        {
            scene_file_path = argv[1];
        }
        else if (argc == 3 || argc == 4)
        {
            width = static_cast<unsigned>(std::stoul(argv[1]));
            height = static_cast<unsigned>(std::stoul(argv[2]));
            if (argc == 4)
                scene_file_path = argv[3];
        }
        else if (argc != 1)
        {
            return 1;
        }

        Renderer renderer(width, height, enable_ssaa, ssaa_samples_per_axis, scene_file_path,
                          indirect_samples, roulette_start_bounce);
        return renderer.run();
    }
    catch (const std::exception& exception)
    {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}
