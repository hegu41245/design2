#include "kernel/yosys.h"
#include "kernel/sigtools.h"

USING_YOSYS_NAMESPACE
PRIVATE_NAMESPACE_BEGIN

static bool is_const_0_1(const SigSpec &s, int &v, SigMap &sigmap)
{
	SigSpec ss = sigmap(s);
	if (ss.size() != 1)
		return false;
	if (!ss.is_fully_const())
		return false;
	auto bit = ss.as_const().bits.at(0);
	if (bit == State::S0) { v = 0; return true; }
	if (bit == State::S1) { v = 1; return true; }
	return false;
}

static bool is_same_bit(const SigSpec &a, const SigSpec &b, SigMap &sigmap)
{
	SigSpec aa = sigmap(a);
	SigSpec bb = sigmap(b);
	if (aa.size() != 1 || bb.size() != 1)
		return false;
	return aa[0] == bb[0];
}

struct OptExprDemoPass : public Pass {
	OptExprDemoPass() : Pass("opt_expr_demo", "demo opt_expr-like simplifications (plugin)") {}

	void execute(std::vector<std::string> args, Design *design) override
	{
		log_header(design, "Executing OPT_EXPR_DEMO (plugin)\n");
		extra_args(args, 1, design);

		for (auto module : design->selected_modules())
		{
			SigMap sigmap(module);

			bool changed = true;
			for (int iter = 0; iter < 200 && changed; iter++)
			{
				changed = false;

				std::vector<Cell*> cells;
				cells.reserve(module->cells().size());
				for (auto c : module->cells())
					cells.push_back(c);

				for (auto cell : cells)
				{
					if (cell == nullptr)
						continue;

					if (cell->type == ID($not))
					{
						SigSpec a = cell->getPort(ID::A);
						SigSpec y = cell->getPort(ID::Y);
						if (a.size() != 1 || y.size() != 1)
							continue;

						int av = -1;
						if (is_const_0_1(a, av, sigmap)) {
							module->connect(y, av ? SigSpec(State::S0) : SigSpec(State::S1));
							module->remove(cell);
							changed = true;
							continue;
						}

						continue;
					}

					if (cell->type == ID($and) || cell->type == ID($or) || cell->type == ID($xor))
					{
						SigSpec a = cell->getPort(ID::A);
						SigSpec b = cell->getPort(ID::B);
						SigSpec y = cell->getPort(ID::Y);
						if (a.size() != 1 || b.size() != 1 || y.size() != 1)
							continue;

						int av = -1, bv = -1;
						bool aconst = is_const_0_1(a, av, sigmap);
						bool bconst = is_const_0_1(b, bv, sigmap);

						if (cell->type == ID($and))
						{
							if ((aconst && av == 0) || (bconst && bv == 0)) {
								module->connect(y, SigSpec(State::S0));
								module->remove(cell);
								changed = true;
								continue;
							}
							if (aconst && av == 1) {
								module->connect(y, b);
								module->remove(cell);
								changed = true;
								continue;
							}
							if (bconst && bv == 1) {
								module->connect(y, a);
								module->remove(cell);
								changed = true;
								continue;
							}
							if (is_same_bit(a, b, sigmap)) {
								module->connect(y, a);
								module->remove(cell);
								changed = true;
								continue;
							}
						}

						if (cell->type == ID($or))
						{
							if ((aconst && av == 1) || (bconst && bv == 1)) {
								module->connect(y, SigSpec(State::S1));
								module->remove(cell);
								changed = true;
								continue;
							}
							if (aconst && av == 0) {
								module->connect(y, b);
								module->remove(cell);
								changed = true;
								continue;
							}
							if (bconst && bv == 0) {
								module->connect(y, a);
								module->remove(cell);
								changed = true;
								continue;
							}
							if (is_same_bit(a, b, sigmap)) {
								module->connect(y, a);
								module->remove(cell);
								changed = true;
								continue;
							}
						}

						if (cell->type == ID($xor))
						{
							if (aconst && bconst) {
								module->connect(y, (av ^ bv) ? SigSpec(State::S1) : SigSpec(State::S0));
								module->remove(cell);
								changed = true;
								continue;
							}
							if (aconst && av == 0) {
								module->connect(y, b);
								module->remove(cell);
								changed = true;
								continue;
							}
							if (bconst && bv == 0) {
								module->connect(y, a);
								module->remove(cell);
								changed = true;
								continue;
							}
							if (is_same_bit(a, b, sigmap)) {
								module->connect(y, SigSpec(State::S0));
								module->remove(cell);
								changed = true;
								continue;
							}
						}
					}
				}
			}
		}
	}
} OptExprDemoPass;

PRIVATE_NAMESPACE_END
