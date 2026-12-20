#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

enum class Instruction {
  AT,
  FROM,
  BETWEEN,
};

struct Action {
  Instruction instr;
  std::string source;
  int x{}, y{};
  std::string first_ref{}, second_ref{};
};

Action parse_action(const std::string &statement) {
  auto is = statement.find(" is ");
  if (is == std::string::npos)
    throw std::invalid_argument("Missing 'is'");

  auto source = statement.substr(0, is);
  auto rest = statement.substr(is + 4);
  auto comma = rest.find(',');

  if (rest.starts_with("at ") && comma != std::string::npos) {
    return {.instr = Instruction::AT,
            .source = source,
            .x = std::stoi(rest.substr(3, comma - 3)),
            .y = std::stoi(rest.substr(comma + 1))};
  }

  auto from = rest.find(" from ");
  if (from != std::string::npos && comma < from) {
    return {.instr = Instruction::FROM,
            .source = source,
            .x = std::stoi(rest.substr(0, comma)),
            .y = std::stoi(rest.substr(comma + 1, from - comma - 1)),
            .first_ref = rest.substr(from + 6)};
  }

  auto and_pos = rest.find(" and ");
  if (rest.starts_with("between ") && and_pos != std::string::npos) {
    return {.instr = Instruction::BETWEEN,
            .source = source,
            .first_ref = rest.substr(8, and_pos - 8),
            .second_ref = rest.substr(and_pos + 5)};
  }

  throw std::invalid_argument("Invalid statement: " + statement);
}

int main() {
  std::ifstream file{"input.txt"};
  if (!file)
    throw std::runtime_error("Could not open file");

  std::unordered_map<std::string, Action> graph;
  for (std::string line; std::getline(file, line);) {
    Action action{parse_action(line)};
    graph[action.source] = action;
  }

  if (!graph.contains("SHOVEL"))
    throw std::runtime_error("Missing SHOVEL instruction");

  auto descent = [&](this auto &&self,
                     const std::string &name) -> std::pair<int, int> {
    const auto &action = graph.at(name);
    if (action.instr == Instruction::AT)
      return {action.x, action.y};

    auto [x1, y1] = self(action.first_ref);
    if (action.instr == Instruction::FROM)
      return {x1 + action.x, y1 + action.y};

    auto [x2, y2] = self(action.second_ref);
    return {(x1 + x2) / 2, (y1 + y2) / 2};
  };

  auto [x, y] = descent("SHOVEL");
  std::cout << x << ',' << y << '\n';
}
