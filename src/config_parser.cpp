// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: http://www.viva64.com

#include <fstream>
#include <boost/program_options.hpp>
#include "config_parser.hpp"

namespace po = boost::program_options;

Config read_config(const std::string& filename) {
    Config cfg;
    po::options_description desc("Configuration");
    
    desc.add_options()
        ("abs_err", po::value<double>(&cfg.abs_err)->required())
        ("rel_err", po::value<double>(&cfg.rel_err)->required())
        ("x_start", po::value<double>(&cfg.x_start)->required())
        ("x_end", po::value<double>(&cfg.x_end)->required())
        ("y_start", po::value<double>(&cfg.y_start)->required())
        ("y_end", po::value<double>(&cfg.y_end)->required())
        ("init_steps_x", po::value<int>(&cfg.init_steps_x)->required())
        ("init_steps_y", po::value<int>(&cfg.init_steps_y)->required())
        ("max_iter", po::value<int>(&cfg.max_iter)->required());

    po::variables_map vm;
    std::ifstream file(filename);

    if (!file) {
        throw FileLoadException("Failed to open configuration file " + filename);
    }

    try {
        po::store(po::parse_config_file(file, desc), vm);
        po::notify(vm);
    } catch (const po::error& ex) {
        throw ConfigParseException("Error parsing config: " + std::string(ex.what()));
    }
    
    return cfg;
}
