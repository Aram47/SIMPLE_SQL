#ifndef __SQL_HPP__
#define __SQL_HPP__

#include <iostream>
#include <vector>
#include <unordered_map>
#include "./Table.hpp"

class SQL {
private:
  std::unordered_map<std::string, Table> tables;
private:
	void query_compiler(std::string query);
	void run_command(std::vector<std::string> arr);
public:
  SQL();

	void start();
  int create_table(std::vector<std::string> arr, std::string name);

  bool drop_table(std::string name);

  Table* operator()(std::string name);
};

#endif // __SQL_HPP__