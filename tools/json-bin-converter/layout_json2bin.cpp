#include "jsonbinconverter.h"
#include "commonutils.h"

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

void createBinFile(std::map<std::string, uint16_t> masks, nlohmann::ordered_json grid_data, std::filesystem::path path) {
    std::ofstream bin_file{path, std::ios::binary | std::ios::out};
    std::vector<uint16_t> mapgrid_tiles;

    for (auto tile_data: grid_data) {
        uint16_t temp_tile{0};
        for (const auto& [key, value]: masks) {
            temp_tile |= static_cast<uint16_t>(tile_data[key].template get<uint16_t>() << firstBitOffset(value) & value);
        }
        mapgrid_tiles.push_back(temp_tile);
    }

    for (const uint16_t& tile: mapgrid_tiles) {
        bin_file.write(reinterpret_cast<const char *>(&tile), sizeof(tile));
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        FATAL_ERROR("test");
    }

    std::vector<std::string> file_names;
    for (int i = 1; i < argc; i++) {
        file_names.emplace_back(argv[i]);
    }

    std::filesystem::path path1{"fieldmap_schema.json"};
    std::ifstream json_stream1(path1);
    nlohmann::ordered_json schema_json = nlohmann::json::parse(json_stream1);

    std::map<std::string, uint16_t> masks;
    for (const auto& [key, value]: schema_json["mapgrid_properties"].items()) {
        masks.insert(std::make_pair(key, hexToInt<uint16_t>(value.template get<std::string>())));
    }

    for(auto file_name: file_names) {
        std::filesystem::path layout_path = file_name;
        std::filesystem::path layout_folder = layout_path.parent_path();
        std::ifstream json_stream(layout_path);
        nlohmann::ordered_json layout_json = nlohmann::json::parse(json_stream);

        std::string layout_json_name = layout_json["name"].get<std::string>();
        if (layout_json_name != layout_folder.filename())
        {
            FATAL_ERROR("layout name field does not match folder: %s %s\n", layout_json_name.c_str(), layout_folder.filename().c_str());
        }

        createBinFile(masks, layout_json["map"], layout_folder / "map.bin");
        createBinFile(masks, layout_json["border"], layout_folder / "border.bin");
    }
}
