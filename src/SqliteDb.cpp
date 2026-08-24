#include "SqliteDb.h"

#include <filesystem>
#include "sqlite3.h"

namespace rig {
namespace sqlite {

namespace fs = std::filesystem;

Db::~Db() {
	close();
}

Db::Db(Db&& other) noexcept : m_db(other.m_db), m_error(std::move(other.m_error)) {
	other.m_db = nullptr;
}

Db& Db::operator=(Db&& other) noexcept {
	if (this != &other) {
		close();
		m_db = other.m_db;
		m_error = std::move(other.m_error);
		other.m_db = nullptr;
	}
	return *this;
}

bool Db::open(const std::string& path) {
	close();
	m_error.clear();

	const fs::path file(path);
	if (file.has_parent_path()) {
		std::error_code ec;
		fs::create_directories(file.parent_path(), ec);
		if (ec) {
			m_error = "create_directories: " + ec.message();
			return false;
		}
	}

	const int rc =
		sqlite3_open_v2(path.c_str(), &m_db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
	if (rc != SQLITE_OK) {
		m_error = m_db ? sqlite3_errmsg(m_db) : sqlite3_errstr(rc);
		close();
		return false;
	}
	return true;
}

void Db::close() {
	if (m_db) {
		sqlite3_close(m_db);
		m_db = nullptr;
	}
}

bool Db::exec(const std::string& sql) {
	return exec(sql, {});
}

bool Db::exec(const std::string& sql, const std::vector<Value>& binds) {
	return prepareBindStep(sql, binds, false, nullptr);
}

bool Db::query(const std::string& sql, std::vector<Row>& out) {
	return query(sql, {}, out);
}

bool Db::query(const std::string& sql, const std::vector<Value>& binds, std::vector<Row>& out) {
	out.clear();
	return prepareBindStep(sql, binds, true, &out);
}

std::int64_t Db::lastInsertId() const {
	if (!m_db) {
		return 0;
	}
	return sqlite3_last_insert_rowid(m_db);
}

bool Db::prepareBindStep(const std::string& sql, const std::vector<Value>& binds, bool collectRows,
						 std::vector<Row>* out) {
	m_error.clear();
	if (!m_db) {
		m_error = "database is not open";
		return false;
	}

	sqlite3_stmt* stmt = nullptr;
	int rc = sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr);
	if (rc != SQLITE_OK) {
		m_error = sqlite3_errmsg(m_db);
		return false;
	}

	const int expected = sqlite3_bind_parameter_count(stmt);
	if (static_cast<int>(binds.size()) != expected) {
		m_error = "bind count mismatch";
		sqlite3_finalize(stmt);
		return false;
	}

	for (int i = 0; i < expected; ++i) {
		const Value& v = binds[static_cast<size_t>(i)];
		if (v.isInt) {
			rc = sqlite3_bind_int64(stmt, i + 1, v.integer);
		} else {
			rc = sqlite3_bind_text(stmt, i + 1, v.text.c_str(), -1, SQLITE_TRANSIENT);
		}
		if (rc != SQLITE_OK) {
			m_error = sqlite3_errmsg(m_db);
			sqlite3_finalize(stmt);
			return false;
		}
	}

	while (true) {
		rc = sqlite3_step(stmt);
		if (rc == SQLITE_ROW) {
			if (collectRows && out) {
				Row row;
				const int n = sqlite3_column_count(stmt);
				row.cols.reserve(static_cast<size_t>(n));
				for (int c = 0; c < n; ++c) {
					const unsigned char* text = sqlite3_column_text(stmt, c);
					row.cols.emplace_back(text ? reinterpret_cast<const char*>(text) : "");
				}
				out->push_back(std::move(row));
			}
			continue;
		}
		if (rc == SQLITE_DONE) {
			sqlite3_finalize(stmt);
			return true;
		}
		m_error = sqlite3_errmsg(m_db);
		sqlite3_finalize(stmt);
		return false;
	}
}

} // namespace sqlite
} // namespace rig
