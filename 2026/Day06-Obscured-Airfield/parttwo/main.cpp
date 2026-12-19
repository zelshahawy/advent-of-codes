#include <algorithm>
#include <charconv>
#include <fstream>
#include <iostream>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

using Graph = std::unordered_map<int, std::vector<int>>;
using Grid = std::vector<std::vector<int>>;

Graph parse_graph(const std::string &file_name) {
  std::ifstream file(file_name);
  if (!file)
    throw std::runtime_error("could not open file");

  Graph graph;
  for (std::string line; std::getline(file, line);) {
    auto dash = line.find('-');
    int node = std::stoi(line.substr(0, dash));
    for (auto part :
         std::string_view(line).substr(dash + 1) | std::views::split(',')) {
      int nbr{};
      std::from_chars(part.data(), part.data() + part.size(), nbr);
      graph[node].push_back(nbr);
      graph[nbr].push_back(node);
    }
  }
  return graph;
}

std::unordered_map<int, int> distances_from(const Graph &graph, int start) {
  std::unordered_map<int, int> dist{{start, 0}};
  std::queue<int> q;
  q.push(start);

  while (!q.empty()) {
    int curr = q.front();
    q.pop();

    for (int neighbor : graph.at(curr)) {
      if (dist.emplace(neighbor, dist.at(curr) + 1).second)
        q.push(neighbor);
    }
  }
  return dist;
}

std::vector<std::vector<int>> parse_grid(const Graph &graph) {
  std::vector<int> corners;
  for (const auto &[id, neighbors] : graph) {
    if (neighbors.size() == 2)
      corners.push_back(id);
  }
  if (corners.size() != 4)
    throw std::runtime_error("expected four corners");

  const auto left = distances_from(graph, corners.front());
  std::ranges::sort(corners, {}, [&](int id) { return left.at(id); });
  const int top_right = corners[1];
  const auto right = distances_from(graph, top_right);
  const int side = left.at(top_right) + 1;

  std::vector grid(side, std::vector<int>(side));
  for (const auto &[id, d_left] : left) {
    const int x = (d_left - right.at(id) + side - 1) / 2;
    const int y = d_left - x;
    grid.at(y).at(x) = id;
  }
  return grid;
}

template <typename T>
void rotate(std::vector<std::vector<T>> &mat, int degrees) {
  if (degrees % 90 != 0) {
    throw std::invalid_argument("Degrees must be a multiple of 90");
  }
  const size_t n = mat.size();
  if (n == 0)
    return;

  const int turns = ((degrees / 90) % 4 + 4) % 4;
  if (turns == 0)
    return;

  if (turns == 2) {
    std::reverse(mat.begin(), mat.end());
    for (auto &row : mat) {
      std::reverse(row.begin(), row.end());
    }
    return;
  }

  for (size_t r = 0; r < n; ++r) {
    for (size_t c = r + 1; c < n; ++c) {
      std::swap(mat[r][c], mat[c][r]);
    }
  }

  if (turns == 1) {
    for (auto &row : mat) {
      std::reverse(row.begin(), row.end());
    }
  } else {
    std::reverse(mat.begin(), mat.end());
  }
}

template <typename T>
void reflect_horizontal_in_place(std::vector<std::vector<T>> &mat) {
  for (auto &row : mat) {
    std::reverse(row.begin(), row.end());
  }
}

std::pair<int, int> find_rc(const Grid &grid, int id) {
  for (int r{0}; r < std::ssize(grid); ++r) {
    for (int c = 0; c < std::ssize(grid[r]); ++c) {
      if (grid[r][c] == id)
        return {r, c};
    }
  }
  throw std::runtime_error("ID not found");
}

int main() {
  Graph graph{parse_graph("input.txt")};
  Grid grid{parse_grid(graph)};

  int dx{}, dy{};
  auto valid = [&]() -> bool {
    auto [r1, c1] = find_rc(grid, 1);
    auto [r2, c2] = find_rc(grid, 2);
    auto [r3, c3] = find_rc(grid, 3);

    dx = 47 - c1;
    dy = 30 - r1;

    return c2 + dx == 29 && r2 + dy == 59 && c3 + dx == 56 && r3 + dy == 35;
  };
  std::vector<int> degrees{0, 90, 180, 270};
  for (auto degree : degrees) {
    rotate(grid, degree);
    if (valid()) {
      auto [r, c] = find_rc(grid, 2026);
      std::cout << c + dx << ',' << r + dy << '\n';
    }
    reflect_horizontal_in_place(grid);
    if (valid()) {
      auto [r, c] = find_rc(grid, 2026);
      std::cout << c + dx << ',' << r + dy << '\n';
    }
    reflect_horizontal_in_place(grid);
  }
}
