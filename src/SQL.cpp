#include "../header/SQL.hpp"
#include <algorithm>

SQL::SQL() : persistence("data")
{
	persistence.initialize();
	load_all_tables();
}

void SQL::load_all_tables()
{
	std::vector<std::string> table_names = persistence.get_all_table_names();
	for (const auto &table_name : table_names)
	{
		Table *loaded_table = persistence.load_table_json(table_name);
		if (loaded_table)
		{
			tables[table_name] = *loaded_table;
			delete loaded_table;
			std::cout << "Loaded table: " << table_name << std::endl;
		}
	}
}

void SQL::start()
{
	std::string query;
	while (true)
	{
		std::cout << "SQL> ";
		std::getline(std::cin, query);
		if (query == "exit")
			break;
		query_compiler(query);
	}
}

void SQL::query_compiler(std::string query)
{
	std::vector<std::string> arr;
	std::string word;
	bool in_quotes = false;
	for (size_t i = 0; i < query.length(); ++i)
	{
		char c = query[i];
		if (c == '"')
		{
			in_quotes = !in_quotes;
			word += c;
		}
		else if (c == ' ' && !in_quotes)
		{
			if (!word.empty())
			{
				// Clean up parentheses and semicolons
				word.erase(std::remove(word.begin(), word.end(), '('), word.end());
				word.erase(std::remove(word.begin(), word.end(), ')'), word.end());
				word.erase(std::remove(word.begin(), word.end(), ';'), word.end());
				word.erase(std::remove(word.begin(), word.end(), ','), word.end());
				if (!word.empty())
					arr.push_back(word);
			}
			word.clear();
		}
		else
		{
			word += c;
		}
	}
	// Process final word
	if (!word.empty())
	{
		word.erase(std::remove(word.begin(), word.end(), '('), word.end());
		word.erase(std::remove(word.begin(), word.end(), ')'), word.end());
		word.erase(std::remove(word.begin(), word.end(), ';'), word.end());
		word.erase(std::remove(word.begin(), word.end(), ','), word.end());
		if (!word.empty())
			arr.push_back(word);
	}
	run_command(arr);
}

void SQL::run_command(std::vector<std::string> arr)
{
	if (arr.empty())
		return;
	std::string command = arr[0];
	if (command == "CREATE")
	{
		if (arr.size() < 3 || arr[1] != "TABLE")
		{
			std::cout << "Syntax error\n";
			return;
		}
		std::string name = arr[2];
		std::vector<std::string> columns(arr.begin() + 3, arr.end());
		int result = create_table(columns, name);
		if (result == 0)
		{
			std::cout << "Table created successfully\n";
		}
		else if (result == 1)
		{
			std::cout << "Table already exists\n";
		}
		else
		{
			std::cout << "Error creating table\n";
		}
	}
	else if (command == "DROP")
	{
		if (arr.size() != 3 || arr[1] != "TABLE")
		{
			std::cout << "Syntax error\n";
			return;
		}
		std::string name = arr[2];
		if (drop_table(name))
		{
			std::cout << "Table dropped successfully\n";
		}
		else
		{
			std::cout << "Table not found\n";
		}
	}
	else if (command == "SELECT")
	{
		if (arr.size() < 4 || arr[1] != "*" || arr[2] != "FROM")
		{
			std::cout << "Syntax error\n";
			return;
		}
		std::string name = arr[3];
		Table *table = (*this)(name);
		if (table)
		{
			if (arr.size() >= 7 && arr[4] == "WHERE")
			{
				// SELECT * FROM table WHERE key = value
				std::string key = arr[5];
				std::string value = arr[7];
				Table result = table->select(key, value);
				for (const auto &row : result._rows())
				{
					for (const auto &value : row)
					{
						std::cout << value << " ";
					}
					std::cout << "\n";
				}
			}
			else
			{
				// SELECT * FROM table
				for (const auto &row : table->_rows())
				{
					for (const auto &value : row)
					{
						std::cout << value << " ";
					}
					std::cout << "\n";
				}
			}
		}
		else
		{
			std::cout << "Table not found\n";
		}
	}
	else if (command == "DELETE")
	{
		if (arr.size() != 4 || arr[1] != "FROM")
		{
			std::cout << "Syntax error\n";
			return;
		}
		std::string name = arr[2];
		Table *table = (*this)(name);
		if (table)
		{
			table->delete_from();
			// Persist changes
			persistence.save_table_both(name, *table);
			std::cout << "All rows deleted successfully\n";
		}
		else
		{
			std::cout << "Table not found\n";
		}
	}
	else if (command == "UPDATE")
	{
		if (arr.size() != 6 || arr[2] != "SET" || arr[4] != "WHERE")
		{
			std::cout << "Syntax error\n";
			return;
		}
		std::string name = arr[1];
		Table *table = (*this)(name);
		if (table)
		{
			std::string key1 = arr[3];
			std::string new_value = arr[5];
			std::string key2 = arr[4];
			std::string current_value = arr[5];
			table->update_set(key1, current_value, new_value);
			// Persist changes
			persistence.save_table_both(name, *table);
			std::cout << "Rows updated successfully\n";
		}
		else
		{
			std::cout << "Table not found\n";
		}
	}
	else if (command == "INSERT")
	{
		if (arr.size() < 5 || arr[1] != "INTO" || arr[3] != "VALUES")
		{
			std::cout << "Syntax error\n";
			return;
		}
		std::string name = arr[2];
		Table *table = (*this)(name);
		if (table)
		{
			std::vector<std::string> values(arr.begin() + 4, arr.end());
			if (table->insert(values))
			{
				// Persist changes
				persistence.save_table_both(name, *table);
				std::cout << "Row inserted successfully\n";
			}
		}
		else
		{
			std::cout << "Table not found\n";
		}
	}
	else
	{
		std::cout << "Unknown command\n";
	}
}

int SQL::create_table(std::vector<std::string> arr, std::string name)
{
	if (tables.find(name) != tables.end())
	{
		return 1; // Table already exists
	}
	tables[name] = Table(arr);
	// Persist the new table
	persistence.save_table_both(name, tables[name]);
	return 0; // Table created successfully
}

bool SQL::drop_table(std::string name)
{
	auto it = tables.find(name);
	if (it != tables.end())
	{
		// Delete from disk before removing from memory
		persistence.delete_table_files(name);
		tables.erase(it);
		return true; // Table dropped successfully
	}
	return false; // Table not found
}

Table *SQL::operator()(std::string name)
{
	auto it = tables.find(name);
	if (it != tables.end())
	{
		return &(it->second); // Return pointer to the table
	}
	return nullptr; // Table not found
}