// Pre-analysis setup for a Wizardry 6 module (Aztec C86 small model, real mode).
// Args: <input dir>. Expects <dir>/<program>.data and <dir>/<program>.labels from ghidra_prep.py.
//@category Wiz6
import java.io.ByteArrayInputStream;
import java.math.BigInteger;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.address.SegmentedAddressSpace;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.ProgramContext;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.SymbolTable;

public class WizSetup extends GhidraScript {

    /** Aztec appends '_' to C names; show the C name. Keep $-helpers as they are. */
    static String cName(String n) {
        if (!n.startsWith("$") && n.endsWith("_") && n.length() > 1) {
            return n.substring(0, n.length() - 1);
        }
        return n;
    }

    @Override
    public void run() throws Exception {
        Path in = Path.of(getScriptArgs()[0]);
        String name = currentProgram.getName();
        List<String> lines = Files.readAllLines(in.resolve(name + ".labels"));
        String[] h = lines.get(0).split("\\s+");   // # module X load_seg S dgroup D code_size N
        int loadSeg = Integer.parseInt(h[4], 16);
        int dgroup = Integer.parseInt(h[6], 16);
        int cseg = loadSeg, dseg = loadSeg + dgroup;

        SegmentedAddressSpace sp =
            (SegmentedAddressSpace) currentProgram.getAddressFactory().getDefaultAddressSpace();
        Memory mem = currentProgram.getMemory();

        MemoryBlock code = mem.getBlock(sp.getAddress(cseg, 0));
        if (code == null) {
            throw new IllegalStateException("code not loaded at " + Integer.toHexString(cseg) + ":0000");
        }
        code.setName("CODE");
        code.setPermissions(true, false, true);

        byte[] data = Files.readAllBytes(in.resolve(name + ".data"));
        MemoryBlock db = mem.createInitializedBlock("DGROUP", sp.getAddress(dseg, 0),
            new ByteArrayInputStream(data), data.length, monitor, false);
        db.setPermissions(true, true, false);

        // Small model: DS = SS = DGROUP throughout; the decompiler resolves near
        // data pointers through DS.
        ProgramContext ctx = currentProgram.getProgramContext();
        for (String r : new String[] { "DS", "SS" }) {
            Register reg = currentProgram.getRegister(r);
            ctx.setValue(reg, code.getStart(), code.getEnd(), BigInteger.valueOf(dseg));
        }

        SymbolTable st = currentProgram.getSymbolTable();
        AddressSet seeds = new AddressSet();
        int nlab = 0;
        for (String line : lines.subList(1, lines.size())) {
            String[] f = line.trim().split("\\s+");
            if (f.length < 4) continue;
            int off = Integer.parseInt(f[1], 16);
            Address a = f[0].equals("CS") ? sp.getAddress(cseg, off) : sp.getAddress(dseg, off);
            String sym = cName(f[2]);
            st.createLabel(a, sym, SourceType.IMPORTED).setPrimary();
            nlab++;
            if (f[0].equals("CS")) {
                seeds.add(a);
                if (f[3].equals("entry")) st.addExternalEntryPoint(a);
            }
        }

        // Every Aztec-compiled function starts with "push bp; mov bp,sp" (55 8B EC).
        byte[] cb = new byte[(int) code.getSize()];
        code.getBytes(code.getStart(), cb);
        int nprol = 0;
        for (int i = 0; i + 2 < cb.length; i++) {
            if ((cb[i] & 0xff) == 0x55 && (cb[i + 1] & 0xff) == 0x8b && (cb[i + 2] & 0xff) == 0xec) {
                seeds.add(sp.getAddress(cseg, i));
                nprol++;
            }
        }

        new DisassembleCommand(seeds, null, true).applyTo(currentProgram, monitor);
        int nfun = 0;
        for (Address a : seeds.getAddresses(true)) {
            if (getFunctionAt(a) == null && getInstructionAt(a) != null) {
                Function fn = createFunction(a, null);
                if (fn != null) nfun++;
            }
        }
        println(String.format("WizSetup %s: %d labels, %d prologues, %d functions seeded",
            name, nlab, nprol, nfun));
    }
}
