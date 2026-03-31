#ifndef CONFIG_PARSER_HPP
#define CONFIG_PARSER_HPP

#include <boost/program_options.hpp>

class FileLoadException : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

class ConfigParseException : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Config {
    double abs_err;
    double rel_err;
    double x_start;
    double x_end;
    double y_start;
    double y_end;
    int init_steps_x;
    int init_steps_y;
    int max_iter;
};

Config read_config(const std::string &filename);

#endif
