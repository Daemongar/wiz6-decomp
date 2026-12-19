// Export the user-defined global names of this program (functions and labels) as
// "SEG OFF name" lines (SEG = CS or DS) to <out dir>/<program>.txt.
// Args: <out dir>
//@category Wiz6
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.SegmentedAddress;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolType;

public class WizNamesExport extends GhidraScript {
    @Override
    public void run() throws Exception {
        Path out = Path.of(getScriptArgs()[0]);
        Files.createDirectories(out);
        MemoryBlock code = currentProgram.getMemory().getBlock("CODE");
        MemoryBlock data = currentProgram.getMemory().getBlock("DGROUP");
        long cbase = ((SegmentedAddress) code.getStart()).getSegment() * 16L;
        long dbase = ((SegmentedAddress) data.getStart()).getSegment() * 16L;
        int n = 0;
        try (PrintWriter w = new PrintWriter(Files.newBufferedWriter(out.resolve(currentProgram.getName() + ".txt")))) {
            for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(true)) {
                if (s.getSource() != SourceType.USER_DEFINED || !s.isPrimary() || s.isExternal()
                        || !s.getParentNamespace().isGlobal()) continue;
                SymbolType t = s.getSymbolType();
                if (t != SymbolType.FUNCTION && t != SymbolType.LABEL) continue;
                Address a = s.getAddress();
                long lin = a.getOffset();
                if (code.contains(a)) {
                    w.printf("CS %04x %s%n", lin - cbase, s.getName());
                } else if (data.contains(a)) {
                    w.printf("DS %04x %s%n", lin - dbase, s.getName());
                } else continue;
                n++;
            }
        }
        println("WizNamesExport " + currentProgram.getName() + ": " + n + " user names");
    }
}
