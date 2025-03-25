# Thread Pool

A C++11 Thread Pool library based on "C++ Concurrency in Action" by Anthony Williams.

## Features

- **Thread Pool**: Efficiently manage a pool of worker threads to execute tasks concurrently.
- **Work Stealing Queue**: Implemented to balance the workload among threads.
- **Parallel Algorithms**: Includes parallel implementations of common algorithms like accumulate and quicksort.

## Requirements

- C++11 or later toolchain
- CMake 3.10 or later
- Internet connection (for fetching from GitHub)

## Building the Project

1. Clone the repository:

    ```sh
    git clone https://github.com/3dgep/thread_pool.git
    cd thread_pool
    ```

2. Create a build directory and configure the project with CMake:

    ```sh
    mkdir build
    cd build
    cmake -DTHREAD_POOL_TESTS=ON -DTHREAD_POOL_PERF=ON
    ```

3. Build the project:

    ```sh
    cmake --build .
    ```

## Running Tests

To run the unit tests, use CTest:

```sh
ctest --output-on-failure
```

## Usage

Include the thread pool header in your project:

```cpp
#include "thread_pool.hpp"
```

Here is an example of how to use the thread pool:

```cpp
#include "thread_pool.hpp"
#include <iostream>

void example_task() {
    std::cout << "Task executed by thread pool" << std::endl;
}

int main() {
    thread_pool::thread_pool pool(4); // Create a thread pool with 4 threads

    for (int i = 0; i < 10; ++i) {
        pool.submit(example_task);
    }

    pool.wait_for_tasks(); // Wait for all tasks to complete

    return 0;
}
```

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## Acknowledgements

- Based on "C++ Concurrency in Action" by Anthony Williams.
- Uses Google Test for unit testing.
- Uses Google Benchmark for performance testing.

## Contributing

Contributions are welcome! Please open an issue or submit a pull request on GitHub.

## Contact

For any questions or suggestions, please contact [jeremiah@3dgep.com](mailto:jeremiah@3dgep.com).
