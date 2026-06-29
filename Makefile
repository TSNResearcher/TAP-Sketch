.PHONY: all makefiles clean run run-all summary threshold memory

all:
	./scripts/build.sh

makefiles:
	cd src && opp_makemake -f -o tapsketchsim

clean:
	@if [ -f src/Makefile ]; then $(MAKE) -C src clean; fi
	@rm -f src/Makefile src/Makefile.inc src/*_m.cc src/*_m.h src/tapsketchsim src/tapsketchsim_dbg src/tapsketchsim.exe src/tapsketchsim_dbg.exe

run: all
	./scripts/run_one.sh

run-all: all
	./scripts/run_all.sh

threshold: all
	./scripts/run_threshold_sensitivity.sh

memory: all
	./scripts/run_memory_sensitivity.sh

summary:
	python3 scripts/summarize_scalars.py results > results/summary.csv
	python3 scripts/aggregate_summary.py results/summary.csv > results/summary_agg.csv
