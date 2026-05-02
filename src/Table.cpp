#include <iostream>
#include <algorithm>
#include "../header/Table.hpp"

Table::Table() {}

Table::Table(std::vector<std::string> r)
{
	rows.push_back(r);
}

std::vector<std::vector<std::string>> Table::_rows() const
{
	return this->rows;
}

bool Table::insert(std::vector<std::string> arr)
{
	if (arr.size() != rows[0].size())
	{
		std::cout << "Error: Number of values does not match number of columns\n";
		return false;
	}
	rows.push_back(arr);
	return true;
}

Table Table::select()
{
	Table result(rows[0]);
	for (const auto &row : rows)
	{
		result.insert(row);
	}
	return result;
}

Table Table::select(std::string key, std::string value)
{
	Table result(rows[0]);
	int key_index = -1;
	for (size_t i = 0; i < rows[0].size(); ++i)
	{
		if (rows[0][i] == key)
		{
			key_index = i;
			break;
		}
	}
	if (key_index == -1)
	{
		std::cout << "Error: Key not found\n";
		return result;
	}
	for (const auto &row : rows)
	{
		if (row[key_index] == value)
		{
			result.insert(row);
		}
	}
	return result;
}

void Table::delete_from()
{
	rows.clear();
}

void Table::delete_from(std::string key, std::string value)
{
	int key_index = -1;
	for (size_t i = 0; i < rows[0].size(); ++i)
	{
		if (rows[0][i] == key)
		{
			key_index = i;
			break;
		}
	}
	if (key_index == -1)
	{
		std::cout << "Error: Key not found\n";
		return;
	}
	rows.erase(std::remove_if(rows.begin(), rows.end(),
														[key_index, value](const std::vector<std::string> &row)
														{
															return row[key_index] == value;
														}),
						 rows.end());
}

void Table::update_set(std::string key1, std::string current_value, std::string new_value)
{
	int key_index = -1;
	for (size_t i = 0; i < rows[0].size(); ++i)
	{
		if (rows[0][i] == key1)
		{
			key_index = i;
			break;
		}
	}
	if (key_index == -1)
	{
		std::cout << "Error: Key not found\n";
		return;
	}
	for (auto &row : rows)
	{
		if (row[key_index] == current_value)
		{
			row[key_index] = new_value;
		}
	}
}

void Table::update_set(std::string key1, std::string current_value, std::string key2, std::string new_value)
{
	int key1_index = -1;
	int key2_index = -1;
	for (size_t i = 0; i < rows[0].size(); ++i)
	{
		if (rows[0][i] == key1)
		{
			key1_index = i;
		}
		if (rows[0][i] == key2)
		{
			key2_index = i;
		}
	}
	if (key1_index == -1 || key2_index == -1)
	{
		std::cout << "Error: Key not found\n";
		return;
	}
	for (auto &row : rows)
	{
		if (row[key1_index] == current_value)
		{
			row[key2_index] = new_value;
		}
	}
}
