// Apply names to this program from <dir>/<program>.txt, lines:
//   SET CS|DS OFF name    name the function (or the primary label) at that address
//   DEL CS|DS OFF         remove a user-defined name there
// Args: <dir>
//@category Wiz6
import java.nio.file.Files;
import java.nio.file.Path;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.SegmentedAddress;
import ghidra.program.model.address.SegmentedAddressSpace;
import ghidra.program.model.listing.Function;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;

public class WizNamesApply extends GhidraScript {
    @Override
    public void run() throws Exception {
        Path f = Path.of(getScriptArgs()[0]).resolve(currentProgram.getName() + ".txt");
        if (!Files.exists(f)) return;
        MemoryBlock code = currentProgram.getMemory().getBlock("CODE");
        MemoryBlock data = currentProgram.getMemory().getBlock("DGROUP");
        int cseg = ((SegmentedAddress) code.getStart()).getSegment();
        int dseg = ((SegmentedAddress) data.getStart()).getSegment();
        SegmentedAddressSpace sp =
            (SegmentedAddressSpace) currentProgram.getAddressFactory().getDefaultAddressSpace();
        SymbolTable st = currentProgram.getSymbolTable();
        int set = 0, del = 0, err = 0;

        for (String line : Files.readAllLines(f)) {
            String[] p = line.trim().split("\\s+");
            if (p.length < 3) continue;
            Address a = sp.getAddress(p[1].equals("CS") ? cseg : dseg, Integer.parseInt(p[2], 16));
            Function fn = getFunctionAt(a);
            Symbol cur = fn != null ? fn.getSymbol() : st.getPrimarySymbol(a);
            try {
                if (p[0].equals("SET")) {
                    String name = p[3];
                    if (cur != null && cur.getName().equals(name) && cur.getSource() == SourceType.USER_DEFINED) continue;
                    if (fn != null) {
                        fn.setName(name, SourceType.USER_DEFINED);
                    } else if (cur != null && !cur.isDynamic()) {
                        cur.setName(name, SourceType.USER_DEFINED);
                    } else {
                        st.createLabel(a, name, SourceType.USER_DEFINED).setPrimary();
                    }
                    set++;
                } else if (p[0].equals("DEL") && cur != null && cur.getSource() == SourceType.USER_DEFINED) {
                    if (fn != null) {
                        fn.setName(null, SourceType.DEFAULT);
                    } else {
                        cur.delete();
                    }
                    del++;
                }
            } catch (Exception e) {
                printerr("WizNamesApply " + currentProgram.getName() + ": " + line + ": " + e.getMessage());
                err++;
            }
        }
        println(String.format("WizNamesApply %s: %d set, %d removed, %d errors",
            currentProgram.getName(), set, del, err));
    }
}
