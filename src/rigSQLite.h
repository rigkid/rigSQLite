#pragma once

#include "core/pack/IPack.h"

namespace rigkit {

/**
 * @brief SQLite file I/O pack — links the amalgamation; apps use `rig::sqlite::Db`.
 * @details Registers nothing. Database handles stay in the helper, not in POD.
 */
class rigSQLite : public IPack {
  public:
	rigSQLite();
	bool init() override;
	void setup() override;
};

} // namespace rigkit
