#include "kernel/yosys.h"
#include "kernel/sigtools.h"

USING_YOSYS_NAMESPACE
PRIVATE_NAMESPACE_BEGIN

static bool sig_is_1bit(const SigSpec &s)
{
	return s.size() == 1;
}

static std::string bit_key(const SigBit &b)
{
	if (b.wire == nullptr)
		return std::string("C:") + (b == State::S1 ? "1" : "0");
	return log_id(b.wire) + ":" + std::to_string(b.offset);
}

static std::string cell_key(Cell *cell, SigMap &sigmap)
{
	if (cell->type == ID($not)) {
		SigSpec a = sigmap(cell->getPort(ID::A));
		if (!sig_is_1bit(a))
			return "";
		return std::string("$not(") + bit_key(a[0]) + ")";
	}

	if (cell->type == ID($and) || cell->type == ID($or) || cell->type == ID($xor)) {
		SigSpec a = sigmap(cell->getPort(ID::A));
		SigSpec b = sigmap(cell->getPort(ID::B));
		if (!sig_is_1bit(a) || !sig_is_1bit(b))
			return "";
		std::string ka = bit_key(a[0]);
		std::string kb = bit_key(b[0]);
		if (kb < ka)
			std::swap(ka, kb);
		return std::string(log_id(cell->type)) + "(" + ka + "," + kb + ")";
	}

	return "";
}

struct OptCseDemoPass : public Pass {
	OptCseDemoPass() : Pass("opt_cse_demo", "demo common subexpression elimination by merging identical logic cells (plugin)") {}

	void execute(std::vector<std::string> args, Design *design) override
	{
		log_header(design, "Executing OPT_CSE_DEMO (plugin)\n");
		extra_args(args, 1, design);

		for (auto module : design->selected_modules())
		{
			SigMap sigmap(module);

			bool changed = true;
			for (int iter = 0; iter < 200 && changed; iter++)
			{
				changed = false;

				dict<std::string, Cell*> seen;
				std::vector<Cell*> cells;
				cells.reserve(module->cells().size());
				for (auto c : module->cells())
					cells.push_back(c);

				for (auto cell : cells)
				{
					if (cell == nullptr)
						continue;

					if (!(cell->type == ID($not) || cell->type == ID($and) || cell->type == ID($or) || cell->type == ID($xor)))
						continue;

					SigSpec y = cell->getPort(ID::Y);
					if (!sig_is_1bit(y))
						continue;

					std::string k = cell_key(cell, sigmap);
					if (k.empty())
						continue;

					if (!seen.count(k)) {
						seen[k] = cell;
						continue;
					}

					Cell *keep = seen.at(k);
					SigSpec ky = keep->getPort(ID::Y);
					if (!sig_is_1bit(ky))
						continue;

					module->connect(y, ky);
					module->remove(cell);
					changed = true;
				}
			}
		}
	}
} OptCseDemoPass;

PRIVATE_NAMESPACE_END
