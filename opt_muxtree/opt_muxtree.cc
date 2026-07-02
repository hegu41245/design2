#include "kernel/yosys.h"
#include "kernel/sigtools.h"

USING_YOSYS_NAMESPACE
PRIVATE_NAMESPACE_BEGIN

static bool same_select(const SigSpec &a, const SigSpec &b, SigMap &sigmap)
{
	if (a.size() != 1 || b.size() != 1)
		return false;
	return sigmap(a)[0] == sigmap(b)[0];
}

static bool is_const_0_1(const SigSpec &s, int &v, SigMap &sigmap)
{
	SigSpec ss = sigmap(s);
	if (ss.size() != 1)
		return false;
	if (ss.is_fully_const()) {
		auto bit = ss.as_const().bits.at(0);
		if (bit == State::S0) { v = 0; return true; }
		if (bit == State::S1) { v = 1; return true; }
	}
	return false;
}

struct OptMuxtreePass : public Pass {
	OptMuxtreePass() : Pass("opt_muxtree", "remove dead branches in mux trees (plugin)") {}

	void execute(std::vector<std::string> args, Design *design) override
	{
		log_header(design, "Executing OPT_MUXTREE (plugin)\n");
		extra_args(args, 1, design);

		for (auto module : design->selected_modules())
		{
			SigMap sigmap(module);

			bool changed = true;
			while (changed)
			{
				changed = false;

				dict<SigBit, Cell*> drv_cell;
				dict<SigBit, int> use_count;

				for (auto cell : module->cells())
				{
					for (auto &conn : cell->connections())
					{
						if (cell->output(conn.first))
						{
							SigSpec ss = sigmap(conn.second);
							for (auto b : ss)
								drv_cell[b] = cell;
						}
					}
				}

				for (auto cell : module->cells())
				{
					for (auto &conn : cell->connections())
					{
						if (cell->input(conn.first))
						{
							SigSpec ss = sigmap(conn.second);
							for (auto b : ss)
								use_count[b]++;
						}
					}
				}

				for (auto cell : module->selected_cells())
				{
					if (cell->type != ID($mux))
						continue;

					SigSpec s = cell->getPort(ID::S);
					SigSpec a = cell->getPort(ID::A);
					SigSpec b = cell->getPort(ID::B);
					SigSpec y = cell->getPort(ID::Y);

					if (s.size() != 1 || y.size() != 1 || a.size() != 1 || b.size() != 1)
						continue;

					int sv = -1;
					if (is_const_0_1(s, sv, sigmap))
					{
						module->connect(y, sv ? a : b);
						module->remove(cell);
						changed = true;
						continue;
					}

					if (sigmap(a)[0] == sigmap(b)[0])
					{
						module->connect(y, a);
						module->remove(cell);
						changed = true;
						continue;
					}

					SigBit abit = sigmap(a)[0];
					SigBit bbit = sigmap(b)[0];
					Cell *acell = drv_cell.count(abit) ? drv_cell.at(abit) : nullptr;
					Cell *bcell = drv_cell.count(bbit) ? drv_cell.at(bbit) : nullptr;

					if (acell != nullptr && acell->type == ID($mux))
					{
						SigSpec as = acell->getPort(ID::S);
						SigSpec aa = acell->getPort(ID::A);
						SigSpec ab = acell->getPort(ID::B);
						SigSpec ay = acell->getPort(ID::Y);

						if (ay.size() == 1 && aa.size() == 1 && ab.size() == 1 && same_select(s, as, sigmap) && sigmap(ay)[0] == abit)
						{
							cell->setPort(ID::A, aa);
							changed = true;
							if (use_count.count(sigmap(ay)[0]) && use_count.at(sigmap(ay)[0]) == 1)
								module->remove(acell);
						}
					}

					if (bcell != nullptr && bcell->type == ID($mux))
					{
						SigSpec bs = bcell->getPort(ID::S);
						SigSpec ba = bcell->getPort(ID::A);
						SigSpec bb = bcell->getPort(ID::B);
						SigSpec by = bcell->getPort(ID::Y);

						if (by.size() == 1 && ba.size() == 1 && bb.size() == 1 && same_select(s, bs, sigmap) && sigmap(by)[0] == bbit)
						{
							cell->setPort(ID::B, bb);
							changed = true;
							if (use_count.count(sigmap(by)[0]) && use_count.at(sigmap(by)[0]) == 1)
								module->remove(bcell);
						}
					}
				}
			}
		}
	}
} OptMuxtreePass;

PRIVATE_NAMESPACE_END

