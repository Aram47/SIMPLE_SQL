#ifndef __PERSISTENCE_HPP__
#define __PERSISTENCE_HPP__

#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include "Table.hpp"

class Persistence
{
private:
	std::string data_dir;

	// Helper methods
	void create_directory_if_not_exists();
	std::string get_json_path(const std::string &table_name);
	std::string get_binary_path(const std::string &table_name);

public:
	Persistence(const std::string &directory = "data");

	// Initialization
	void initialize();

	// Save methods
	bool save_table_json(const std::string &table_name, const Table &table);
	bool save_table_binary(const std::string &table_name, const Table &table);
	void save_table_both(const std::string &table_name, const Table &table);

	// Load methods
	Table *load_table_json(const std::string &table_name);
	Table *load_table_binary(const std::string &table_name);

	// File management
	bool delete_table_files(const std::string &table_name);
	std::vector<std::string> get_all_table_names();
	bool table_exists(const std::string &table_name);
};

#endif // __PERSISTENCE_HPP__
