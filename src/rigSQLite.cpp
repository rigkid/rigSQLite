#include "rigSQLite.h"

#include "core/pack/PackRegistry.h"
#include "core/RigKitEngine.h"

#include <memory>
#include <spdlog/spdlog.h>

namespace rigkit {

rigSQLite::rigSQLite() : IPack("rigSQLite") {}

bool rigSQLite::init() {
	spdlog::info("[rigSQLite] init");
	return true;
}

void rigSQLite::setup() {
	if (!getEngine()) {
		return;
	}
	spdlog::info("[rigSQLite] setup");
}

} // namespace rigkit

namespace {
struct rigSQLiteRegistrar {
	rigSQLiteRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigSQLite", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigSQLite>());
		});
	}
};
static rigSQLiteRegistrar rigSQLite_auto_reg;
} // namespace
