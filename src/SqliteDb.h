#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct sqlite3;

namespace rig {
namespace sqlite {

/// One bound parameter. Integers stay integers; text is bound as SQLITE_TEXT.
struct Value {
	bool isInt = false;
	std::int64_t integer = 0;
	std::string text;

	static Value i(std::int64_t v) {
		Value x;
		x.isInt = true;
		x.integer = v;
		return x;
	}
	static Value t(std::string s) {
		Value x;
		x.text = std::move(s);
		return x;
	}
};

/// One query result row. Every column is text (SQLite converts).
struct Row {
	std::vector<std::string> cols;
};

/**
 * @brief Open / exec / query a SQLite file. One thread (SUDE).
 * @details `sqlite3*` stays here. Bind text rather than concatenating SQL.
 */
class Db {
  public:
	Db() = default;
	~Db();
	Db(const Db&) = delete;
	Db& operator=(const Db&) = delete;
	Db(Db&& other) noexcept;
	Db& operator=(Db&& other) noexcept;

	/// Create parent directories, then open (or create) @p path.
	bool open(const std::string& path);
	void close();
	bool isOpen() const { return m_db != nullptr; }

	bool exec(const std::string& sql);
	bool exec(const std::string& sql, const std::vector<Value>& binds);
	bool query(const std::string& sql, std::vector<Row>& out);
	bool query(const std::string& sql, const std::vector<Value>& binds, std::vector<Row>& out);

	std::int64_t lastInsertId() const;
	const std::string& lastError() const { return m_error; }

  private:
	bool prepareBindStep(const std::string& sql, const std::vector<Value>& binds, bool collectRows,
						 std::vector<Row>* out);

	sqlite3* m_db = nullptr;
	std::string m_error;
};

} // namespace sqlite
} // namespace rig
