# ================================
# Rue Makefile with compile timing
# ================================
CXX       := g++
CXXFLAGS  := -O3 -g -Wall -Wextra -Wpedantic -ftime-report -lffi -fno-omit-frame-pointer
LOGFILE   := build_times.log

VM_SRC  := $(wildcard src/frontend/*.cpp src/vm/*.cpp)

VM_OBJ  := $(VM_SRC:.cpp=.o)

VM_BIN  := rue_flat_vm

all: help

# ================================
# Build targets
# ================================

vm: clean_log $(VM_BIN)

$(VM_BIN): $(VM_OBJ)
	@echo "🔧 Linking $@ ..."
	$(CXX) $(CXXFLAGS) -o $@ $^

# ================================
# Compile each .cpp into .o with timing (no bc)
# ================================
%.o: %.cpp
	@echo "⏳ Compiling $< ..."
	@start=$$(date +%s%N); \
	$(CXX) $(CXXFLAGS) -c $< -o $@; \
	end=$$(date +%s%N); \
	dur_ns=$$((end - start)); \
	dur_s=$$(awk "BEGIN {print $$dur_ns/1000000000}"); \
	printf "%8.3f  %s\n" "$$dur_s" "$<" >> $(LOGFILE)

# ================================
# Utility targets
# ================================

clean:
	@rm -f $(VM_BIN) $(VM_OBJ)
	@echo "Cleaned binaries and object files"

clean_log:
	@rm -f $(LOGFILE)

times:
	@echo ""
	@echo "=============================="
	@echo " Per-file compile times (s) "
	@echo "=============================="
	@[ -f $(LOGFILE) ] && sort -nr $(LOGFILE) || echo "(no timing data)"
	@echo "=============================="

help:
	@echo "Usage:"
	@echo "  make vm     - Build the VM binary (rue_flat_vm)"
	@echo "  make times  - Show per-file compile times"
	@echo "  make clean  - Remove all binaries and object files"
