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

## Example: Tile-based software rasterizer

A common use-case for a thread pool in graphics is **tile-based rendering**, where the
framebuffer is divided into small rectangular tiles and each tile is rendered independently
on a worker thread.  Because tiles do not share output pixels, no synchronization is
needed *inside* a tile task — only at the point where the main thread waits for all
tiles to finish.

### Overview

1. Divide the framebuffer into tiles (e.g., 16×16 pixels each).
2. Submit one task per tile to the thread pool via `pool.submit()`.
3. Collect the `std::future<void>` handles returned by `submit()`.
4. Wait for every tile to finish by calling `.get()` on each future.

### Code

```cpp
#define THREAD_POOL_IMPLEMENTATION
#include "thread_pool.hpp"

#include <algorithm>  // std::min
#include <cstdint>
#include <future>
#include <vector>

// ---- Stub types (replace with your real implementations) ----------------

struct Color { uint8_t r, g, b, a; };

struct Framebuffer {
    int width, height;
    std::vector<Color> pixels;  // row-major: pixel(x,y) = pixels[y * width + x]

    Framebuffer(int w, int h) : width(w), height(h), pixels(w * h) {}
};

struct Triangle { /* vertices, UVs, normals, … */ };

// Renders all triangles that overlap the tile [x0,x1) × [y0,y1).
// Only writes within the tile bounds — no locking required.
void renderTile(Framebuffer& fb,
                const std::vector<Triangle>& triangles,
                int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            // Simplified clear; replace with real rasterization / shading.
            fb.pixels[y * fb.width + x] = {64, 64, 64, 255};
        }
    }
    // drawTriangles(fb, triangles, x0, y0, x1, y1);  // ← real work goes here
}

// -------------------------------------------------------------------------

int main()
{
    constexpr int FB_W      = 1920;
    constexpr int FB_H      = 1080;
    constexpr int TILE_SIZE = 16;   // 16×16 pixel tiles

    Framebuffer fb(FB_W, FB_H);
    std::vector<Triangle> triangles;  // populate with scene geometry

    // Create the thread pool — uses std::thread::hardware_concurrency() threads.
    thread_pool::thread_pool pool;

    // Collect futures so we can wait for every tile.
    std::vector<std::future<void>> futures;

    for (int ty = 0; ty < FB_H; ty += TILE_SIZE) {
        for (int tx = 0; tx < FB_W; tx += TILE_SIZE) {
            const int x0 = tx;
            const int y0 = ty;
            const int x1 = std::min(tx + TILE_SIZE, FB_W);
            const int y1 = std::min(ty + TILE_SIZE, FB_H);

            // Capture loop bounds by value so each lambda owns its tile range.
            futures.push_back(pool.submit([&fb, &triangles, x0, y0, x1, y1]() {
                renderTile(fb, triangles, x0, y0, x1, y1);
            }));
        }
    }

    // Wait for all tiles to complete before presenting the frame.
    for (auto& f : futures) {
        f.get();
    }

    // presentFrame(fb);  // blit to screen / write to file

    return 0;
}
```

### Performance considerations

- **No false sharing between tiles**: each tile task writes only to its own rectangular
  region of the framebuffer.  If false sharing at tile boundaries is a concern, render
  into a per-tile scratch buffer and blit it into the shared framebuffer after all tiles
  finish.
- **Write-combining friendly access**: pixels are stored in row-major order
  (`pixel(x,y) = pixels[y * width + x]`), so the inner `x` loop writes to sequential
  addresses.  Keeping `x` as the inner loop index maximizes write-combining throughput
  on modern CPUs.
- **Tile size trade-off**: smaller tiles (e.g., 8×8) give finer-grained load balancing
  at the cost of more task-scheduling overhead.  16×16 or 32×32 pixels is a practical
  starting point; profile to find the sweet spot for your scene.
- **Future collection**: `pool.submit()` returns a `std::future<T>`.  Storing every
  future and calling `.get()` is the idiomatic way to synchronize with submitted work
  using this library.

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
