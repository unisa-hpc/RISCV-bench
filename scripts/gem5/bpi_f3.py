# gem5 SE-mode configuration that approximates one cluster of the
# Banana Pi BPI-F3 (SpacemiT K1, X60 cores, RVV 1.0, VLEN 256).
#
# Usage: gem5.opt -d <out_dir> scripts/gem5/bpi_f3.py <binary> [args...]
#
# The binary must be static and built for RVV 1.0 (-march=rv64gcv1p0).

import sys

from gem5.components.boards.simple_board import SimpleBoard
from gem5.components.cachehierarchies.classic.private_l1_shared_l2_cache_hierarchy import (
    PrivateL1SharedL2CacheHierarchy,
)
from gem5.components.memory import SingleChannelDDR4_2400
from gem5.components.processors.cpu_types import CPUTypes
from gem5.components.processors.simple_processor import SimpleProcessor
from gem5.isas import ISA
from gem5.resources.resource import FileResource
from gem5.simulate.simulator import Simulator
from gem5.utils.requires import requires

# Board parameters. Change them here to model another setup.
NUM_CORES = 1        # one core is enough for the single-thread versions; up to 4 per cluster
CLOCK = "1.6GHz"
L1I_SIZE = "32KiB"    # per core
L1D_SIZE = "32KiB"    # per core
L2_SIZE = "512KiB"    # shared by the cluster
MEM_SIZE = "4GiB"     # the board has LPDDR4; DDR4 is the closest gem5 preset
VLEN = 256
ELEN = 64
CPU_TYPE = CPUTypes.TIMING

requires(isa_required=ISA.RISCV)

if len(sys.argv) < 2:
    print("Usage: gem5.opt -d <out_dir> bpi_f3.py <binary> [args...]")
    sys.exit(1)

binary = sys.argv[1]
arguments = sys.argv[2:]

processor = SimpleProcessor(cpu_type=CPU_TYPE, isa=ISA.RISCV, num_cores=NUM_CORES)
for core in processor.cores:
    core.core.isa[0].vlen = VLEN
    core.core.isa[0].elen = ELEN

board = SimpleBoard(
    clk_freq=CLOCK,
    processor=processor,
    memory=SingleChannelDDR4_2400(size=MEM_SIZE),
    cache_hierarchy=PrivateL1SharedL2CacheHierarchy(
        l1d_size=L1D_SIZE, l1i_size=L1I_SIZE, l2_size=L2_SIZE
    ),
)
board.set_se_binary_workload(FileResource(binary), arguments=arguments)

Simulator(board=board).run()
