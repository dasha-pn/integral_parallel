// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: http://www.viva64.com

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <cmath>
#include <iomanip>
#include <thread>
#include <algorithm>
#include <mutex>
#include <atomic>

#include "functions.hpp"
#include "config_parser.hpp"
#include "time_measurements.hpp"

enum IP_error_codes_t {
    IP_err_OK = 0,
    IP_err_WrongArgs = 1,
    IP_err_WrongFuncIdx = 2,
    IP_err_FailedOpenConfig = 3,
    IP_err_FailedReadingConfig = 5,
    IP_err_TooManyIters = 16,
    IP_err_InvalidThreads = 64,
};

template <typename FuncT>
double parallel_integrate_full(FuncT func,
                               double x_start, double x_end, int steps_x,
                               double y_start, double y_end, int steps_y,
                               int num_threads)
{
    if (steps_x <= 0 || steps_y <= 0) return 0.0;

    const double dx = (x_end - x_start) / steps_x;
    const double dy = (y_end - y_start) / steps_y;

    const int n_threads = std::max(1, std::min(num_threads, steps_y));

    std::vector<std::thread> threads;
    threads.reserve(n_threads);

#if defined(SYNC_MUTEX)
    std::mutex mtx;
    double global_sum = 0.0;
#elif defined(SYNC_ATOMIC)
    std::atomic<double> global_sum{0.0};
#else
    std::vector<double> partial_sum(n_threads, 0.0);
#endif

    auto thread = [&](int thread_id, int j_begin, int j_end)
    {
        double local_sum = 0.0;

        for (int j = j_begin; j < j_end; ++j)
        {
            const double y = y_start + j * dy;

            for (int i = 0; i < steps_x; ++i)
            {
                const double x = x_start + i * dx;
                double val = func(x, y);

#if defined(SYNC_MUTEX)
                std::lock_guard<std::mutex> lock(mtx);
                global_sum += val;
#elif defined(SYNC_ATOMIC)
                global_sum += val;
#else
                local_sum += val;
#endif
            }
        }

#if !defined(SYNC_MUTEX) && !defined(SYNC_ATOMIC)
        partial_sum[thread_id] = local_sum;
#endif
    };

    const int base = steps_y / n_threads;
    const int rem  = steps_y % n_threads;

    int j0 = 0;

    for (int t = 0; t < n_threads; ++t)
    {
        const int len = base + (t < rem ? 1 : 0);
        const int j1  = j0 + len;

        threads.emplace_back(thread, t, j0, j1);

        j0 = j1;
    }

    for (auto &th : threads)
    {
        th.join();
    }

    double total_sum = 0.0;

#if defined(SYNC_MUTEX) || defined(SYNC_ATOMIC)
    total_sum = global_sum;
#else
    for (double v : partial_sum)
    {
        total_sum += v;
    }
#endif

    return total_sum * dx * dy;
}

template <typename FuncT>
double parallel_integrate_optimized(FuncT func,
                                    double x_start, double x_end, int steps_x,
                                    double y_start, double y_end, int steps_y,
                                    double prev_res,
                                    int num_threads)
{
    if (steps_x <= 0 || steps_y <= 0) return 0.0;

    const double dx = (x_end - x_start) / steps_x;
    const double dy = (y_end - y_start) / steps_y;

    const int n_threads = std::max(1, std::min(num_threads, steps_y));
    std::vector<std::thread> threads;
    threads.reserve(n_threads);

#if defined(SYNC_MUTEX)
    std::mutex mtx;
    double global_sum = 0.0;
#elif defined(SYNC_ATOMIC)
    std::atomic<double> global_sum{0.0};
#else
    std::vector<double> partial_sum(n_threads, 0.0);
#endif

    auto thread = [&](int thread_id, int j_begin, int j_end) {
        double local_sum = 0.0;

        for (int j = j_begin; j < j_end; ++j) {
            const double y = y_start + j * dy;

            // parity = 1 якщо j парне, 0 якщо j непарне
            const int parity = (j + 1) & 1;
            int i = parity;               // j парне -> i=1; j непарне -> i=0
            const int step = parity + 1;  // j парне -> step=2; j непарне -> step=1

            for (; i < steps_x; i += step) {
                const double x = x_start + i * dx;
                double val = func(x, y);

#if defined(SYNC_MUTEX)
                std::lock_guard<std::mutex> lock(mtx);
                global_sum += val;
#elif defined(SYNC_ATOMIC)
                global_sum += val;
#else
                local_sum += val;
#endif
            }
        }

#if !defined(SYNC_MUTEX) && !defined(SYNC_ATOMIC)
        partial_sum[thread_id] = local_sum;
#endif
    };

    const int base = steps_y / n_threads;
    const int rem  = steps_y % n_threads;

    int j0 = 0;
    for (int t = 0; t < n_threads; ++t) {
        const int len = base + (t < rem ? 1 : 0);
        const int j1 = j0 + len;
        threads.emplace_back(thread, t, j0, j1);
        j0 = j1;
    }

    for (auto &th : threads) th.join();

    double new_points_sum = 0.0;

#if defined(SYNC_MUTEX) || defined(SYNC_ATOMIC)
    new_points_sum = global_sum;
#else
    for (double v : partial_sum) new_points_sum += v;
#endif

    return (prev_res / 4.0) + new_points_sum * dx * dy;
}

int main(int argc, char* argv[])
{
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <func_index> <config_file> <num_threads>\n";
        return IP_err_WrongArgs;
    }

    const int func_index = std::stoi(argv[1]);
    const std::string config_file = argv[2];
    const int num_threads = std::stoi(argv[3]);

    if (num_threads <= 0) {
        std::cerr << "Invalid num_threads " << num_threads << '\n';
        return IP_err_InvalidThreads;
    }

    std::function<double(double, double)> target_func;
    switch (func_index) {
        case 1: target_func = function1; break;
        case 2: target_func = function2; break;
        case 3: target_func = function3; break;
        default:
            std::cerr << "Invalid function index " << func_index << '\n';
            return IP_err_WrongFuncIdx;
    }

    Config cfg;
    try {
        cfg = read_config(config_file);
    } catch (const FileLoadException& e) {
        std::cerr << e.what() << '\n';
        return IP_err_FailedOpenConfig;
    } catch (const ConfigParseException& e) {
        std::cerr << e.what() << '\n';
        return IP_err_FailedReadingConfig;
    }

    // ===================
    // INITIAL INTEGRATION
    // ===================
    auto start_time = get_current_time_fenced();

    int current_steps_x = cfg.init_steps_x;
    int current_steps_y = cfg.init_steps_y;

    double prev_res = parallel_integrate_full(target_func,
                                           cfg.x_start, cfg.x_end, current_steps_x,
                                           cfg.y_start, cfg.y_end, current_steps_y,
                                           num_threads);

    double cur_res = prev_res;
    double abs_err = -1.0;
    double rel_err = -1.0;

    bool converged = false;

#ifdef PRINT_INTERMEDIATE_STEPS
    std::cout << "Initial result: " << std::setprecision(18) << prev_res 
              << " | Steps: " << current_steps_x << "x" << current_steps_y << '\n';
#endif

    // ============================
    // INTEGRATION REFINEMENT CYCLE
    // ============================
    for (int iter = 0; iter < cfg.max_iter; ++iter) {
        current_steps_x *= 2;
        current_steps_y *= 2;

        cur_res = parallel_integrate_optimized(target_func,
                                                cfg.x_start, cfg.x_end, current_steps_x,
                                                cfg.y_start, cfg.y_end, current_steps_y,
                                                prev_res,
                                                num_threads);

        abs_err = std::abs(cur_res - prev_res);
        if (std::abs(cur_res) > 1e-14) {
            rel_err = std::abs(abs_err / cur_res);
        } else {
            rel_err = 0.0;
        }

#ifdef PRINT_INTERMEDIATE_STEPS
        std::cout << "Iter " << iter + 1 << ": " << std::setprecision(18) << cur_res 
                  << " | Steps: " << current_steps_x << "x" << current_steps_y 
                  << " | Abs err: " << abs_err 
                  << " | Rel err: " << rel_err << '\n';
#endif

        if ((abs_err < cfg.abs_err && rel_err < 100 * cfg.rel_err) ||
            (rel_err < cfg.rel_err && abs_err < 100 * cfg.abs_err))
        {
            converged = true;
            break;
        }

        prev_res = cur_res;
    }

    auto finish_time = get_current_time_fenced();
    auto execution_time = finish_time - start_time;

    std::cout << std::setprecision(18) << cur_res << "\n";
    std::cout << abs_err << "\n";
    std::cout << rel_err << "\n";
    std::cout << to_ms(execution_time) << "\n";

    if (!converged) {
        std::cerr << "Failed to reach required precision within max_iter=" << cfg.max_iter << "\n";
        return IP_err_TooManyIters;
    }

    return IP_err_OK;
}
