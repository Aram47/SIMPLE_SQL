#ifndef __TABLE_HPP__
#define __TABLE_HPP__

#include <vector>
#include <string>

class Table
{
private:
	std::vector<std::vector<std::string>> rows;

public:
	Table();
	Table(std::vector<std::string> arr);

	std::vector<std::vector<std::string>> _rows() const;

	bool insert(std::vector<std::string> arr);
	Table select();
	Table select(std::string key, std::string value);
	void delete_from();
	void delete_from(std::string key, std::string value);
	void update_set(
			std::string key1,
			std::string current_value,
			std::string new_value);
	void update_set(
			std::string key1,
			std::string current_value,
			std::string key2,
			std::string new_value);
};

#endif // __TABLE_HPP__