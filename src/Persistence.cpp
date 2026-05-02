#include "../header/Persistence.hpp"
#include <iostream>
#include <sstream>

Persistence::Persistence(const std::string &directory) : data_dir(directory) {}

void Persistence::initialize()
{
	create_directory_if_not_exists();
}

void Persistence::create_directory_if_not_exists()
{
	std::filesystem::create_directories(data_dir);
}

std::string Persistence::get_json_path(const std::string &table_name)
{
	return data_dir + "/" + table_name + ".json";
}

std::string Persistence::get_binary_path(const std::string &table_name)
{
	return data_dir + "/" + table_name + ".bin";
}

bool Persistence::save_table_json(const std::string &table_name, const Table &table)
{
	try
	{
		std::ofstream file(get_json_path(table_name));
		if (!file.is_open())
		{
			std::cerr << "Error: Cannot open JSON file for writing: " << table_name << std::endl;
			return false;
		}

		auto rows = table._rows();
		if (rows.empty())
		{
			file << "{ \"columns\": [], \"rows\": [] }";
			file.close();
			return true;
		}

		// Write JSON structure
		file << "{\n";
		file << "  \"columns\": [";

		// Write column headers (first row)
		for (size_t i = 0; i < rows[0].size(); ++i)
		{
			file << "\"" << rows[0][i] << "\"";
			if (i < rows[0].size() - 1)
				file << ", ";
		}
		file << "],\n";

		// Write data rows
		file << "  \"rows\": [\n";
		for (size_t i = 1; i < rows.size(); ++i)
		{
			file << "    [";
			for (size_t j = 0; j < rows[i].size(); ++j)
			{
				file << "\"" << rows[i][j] << "\"";
				if (j < rows[i].size() - 1)
					file << ", ";
			}
			file << "]";
			if (i < rows.size() - 1)
				file << ",";
			file << "\n";
		}
		file << "  ]\n";
		file << "}\n";

		file.close();
		return true;
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error saving JSON table: " << e.what() << std::endl;
		return false;
	}
}

bool Persistence::save_table_binary(const std::string &table_name, const Table &table)
{
	try
	{
		std::ofstream file(get_binary_path(table_name), std::ios::binary);
		if (!file.is_open())
		{
			std::cerr << "Error: Cannot open binary file for writing: " << table_name << std::endl;
			return false;
		}

		auto rows = table._rows();

		// Write number of columns
		uint32_t num_columns = rows.empty() ? 0 : rows[0].size();
		file.write(reinterpret_cast<char *>(&num_columns), sizeof(uint32_t));

		// Write number of rows (including header)
		uint32_t num_rows = rows.size();
		file.write(reinterpret_cast<char *>(&num_rows), sizeof(uint32_t));

		// Write all rows
		for (const auto &row : rows)
		{
			for (const auto &value : row)
			{
				uint32_t len = value.length();
				file.write(reinterpret_cast<char *>(&len), sizeof(uint32_t));
				file.write(value.c_str(), len);
			}
		}

		file.close();
		return true;
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error saving binary table: " << e.what() << std::endl;
		return false;
	}
}

void Persistence::save_table_both(const std::string &table_name, const Table &table)
{
	save_table_json(table_name, table);
	save_table_binary(table_name, table);
}

Table *Persistence::load_table_json(const std::string &table_name)
{
	try
	{
		std::ifstream file(get_json_path(table_name));
		if (!file.is_open())
		{
			return nullptr;
		}

		std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		file.close();

		Table *table = nullptr;
		std::vector<std::string> columns;

		// Simple JSON parsing
		size_t col_start = content.find("\"columns\": [") + 12;
		size_t col_end = content.find("]", col_start);
		std::string col_str = content.substr(col_start, col_end - col_start);

		// Parse columns
		std::stringstream col_stream(col_str);
		std::string col;
		while (std::getline(col_stream, col, ','))
		{
			// Remove quotes and spaces
			col.erase(0, col.find_first_not_of(" \""));
			col.erase(col.find_last_not_of(" \"") + 1);
			if (!col.empty())
			{
				columns.push_back(col);
			}
		}

		if (columns.empty())
		{
			return nullptr;
		}

		// Create table with header
		table = new Table(columns);

		// Parse rows
		size_t rows_start = content.find("\"rows\": [") + 9;
		size_t rows_end = content.rfind("]");
		std::string rows_str = content.substr(rows_start, rows_end - rows_start);

		size_t row_pos = 0;
		while ((row_pos = rows_str.find("[", row_pos)) != std::string::npos)
		{
			size_t row_end_pos = rows_str.find("]", row_pos);
			std::string row_str = rows_str.substr(row_pos + 1, row_end_pos - row_pos - 1);

			std::vector<std::string> row_values;
			std::stringstream row_stream(row_str);
			std::string value;
			while (std::getline(row_stream, value, ','))
			{
				value.erase(0, value.find_first_not_of(" \""));
				value.erase(value.find_last_not_of(" \"") + 1);
				if (!value.empty())
				{
					row_values.push_back(value);
				}
			}

			if (row_values.size() == columns.size())
			{
				table->insert(row_values);
			}

			row_pos = row_end_pos + 1;
		}

		return table;
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error loading JSON table: " << e.what() << std::endl;
		return nullptr;
	}
}

Table *Persistence::load_table_binary(const std::string &table_name)
{
	try
	{
		std::ifstream file(get_binary_path(table_name), std::ios::binary);
		if (!file.is_open())
		{
			return nullptr;
		}

		uint32_t num_columns = 0;
		uint32_t num_rows = 0;

		file.read(reinterpret_cast<char *>(&num_columns), sizeof(uint32_t));
		file.read(reinterpret_cast<char *>(&num_rows), sizeof(uint32_t));

		if (num_columns == 0 || num_rows == 0)
		{
			file.close();
			return nullptr;
		}

		std::vector<std::string> header;

		// Read all rows
		for (uint32_t i = 0; i < num_rows; ++i)
		{
			std::vector<std::string> row;
			for (uint32_t j = 0; j < num_columns; ++j)
			{
				uint32_t len = 0;
				file.read(reinterpret_cast<char *>(&len), sizeof(uint32_t));

				std::string value(len, '\0');
				file.read(&value[0], len);
				row.push_back(value);
			}

			if (i == 0)
			{
				header = row;
			}
			else
			{
				if (i == 1)
				{
					// First data row, create table
					Table *table = new Table(header);
					table->insert(row);
					// Continue reading remaining rows
					for (uint32_t k = i + 1; k < num_rows; ++k)
					{
						std::vector<std::string> data_row;
						for (uint32_t j = 0; j < num_columns; ++j)
						{
							uint32_t len = 0;
							file.read(reinterpret_cast<char *>(&len), sizeof(uint32_t));
							std::string val(len, '\0');
							file.read(&val[0], len);
							data_row.push_back(val);
						}
						table->insert(data_row);
					}
					file.close();
					return table;
				}
			}
		}

		// If only header row
		if (num_rows == 1)
		{
			Table *table = new Table(header);
			file.close();
			return table;
		}

		file.close();
		return nullptr;
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error loading binary table: " << e.what() << std::endl;
		return nullptr;
	}
}

bool Persistence::delete_table_files(const std::string &table_name)
{
	bool json_deleted = false;
	bool bin_deleted = false;

	try
	{
		std::string json_path = get_json_path(table_name);
		if (std::filesystem::exists(json_path))
		{
			std::filesystem::remove(json_path);
			json_deleted = true;
		}

		std::string bin_path = get_binary_path(table_name);
		if (std::filesystem::exists(bin_path))
		{
			std::filesystem::remove(bin_path);
			bin_deleted = true;
		}
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error deleting table files: " << e.what() << std::endl;
		return false;
	}

	return json_deleted || bin_deleted;
}

std::vector<std::string> Persistence::get_all_table_names()
{
	std::vector<std::string> tables;

	try
	{
		if (!std::filesystem::exists(data_dir))
		{
			return tables;
		}

		for (const auto &entry : std::filesystem::directory_iterator(data_dir))
		{
			if (entry.is_regular_file())
			{
				std::string filename = entry.path().filename().string();
				// Check if filename ends with .json
				if (filename.length() > 5 && filename.substr(filename.length() - 5) == ".json")
				{
					std::string table_name = filename.substr(0, filename.length() - 5);
					tables.push_back(table_name);
				}
			}
		}
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error getting table names: " << e.what() << std::endl;
	}

	return tables;
}

bool Persistence::table_exists(const std::string &table_name)
{
	return std::filesystem::exists(get_json_path(table_name)) ||
				 std::filesystem::exists(get_binary_path(table_name));
}
