// Post-analysis for a Wizardry 6 module: calling convention, library prototypes,
// then decompile every function of this module into <out>/<program>.c.
// Args: <prototype header> <output dir>
//@category Wiz6
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.app.services.DataTypeManagerService;
import ghidra.app.util.cparser.C.CParserUtils;
import ghidra.program.model.data.FunctionDefinitionDataType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class WizPost extends GhidraScript {

    static final int OVERLAY_ORG = 0x4572;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        Path header = Path.of(args[0]);
        Path outDir = Path.of(args[1]);
        Files.createDirectories(outDir);
        String name = currentProgram.getName();
        boolean overlay = !name.equals("WROOT");

        // Aztec small model: caller pops args, near calls. $-helpers ($lml, $swt...)
        // take register arguments, so leave those alone.
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            if (!f.getName().startsWith("$")) {
                f.setCallingConvention("__cdecl16near");
            }
        }

        int applied = 0;
        List<String> missing = new ArrayList<>();
        for (String line : Files.readAllLines(header)) {
            line = line.trim();
            if (line.isEmpty() || line.startsWith("/*") || line.startsWith("*")) continue;
            FunctionDefinitionDataType sig =
                CParserUtils.parseSignature((DataTypeManagerService) null, currentProgram, line);
            if (sig == null) { missing.add("unparsed: " + line); continue; }
            List<Function> fs = getGlobalFunctions(sig.getName());
            for (Function f : fs) {
                if (new ApplyFunctionSignatureCmd(f.getEntryPoint(), sig, SourceType.IMPORTED)
                        .applyTo(currentProgram, monitor)) {
                    f.setCallingConvention("__cdecl16near");
                    applied++;
                }
            }
        }

        DecompInterface di = new DecompInterface();
        di.setOptions(new DecompileOptions());
        di.openProgram(currentProgram);
        int total = 0, ok = 0, unnamed = 0;
        List<String> failed = new ArrayList<>();
        try (PrintWriter out = new PrintWriter(Files.newBufferedWriter(outDir.resolve(name + ".c")))) {
            out.println("/* " + name + ": Ghidra decompilation (reference only, not matching source) */");
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                int off = (int) f.getEntryPoint().getOffset() & 0xffff;
                if (overlay && off < OVERLAY_ORG) continue;   // root code lives in WROOT.c
                total++;
                if (f.getName().startsWith("FUN_")) unnamed++;
                DecompileResults r = di.decompileFunction(f, 60, monitor);
                if (r.decompileCompleted() && r.getDecompiledFunction() != null) {
                    ok++;
                    out.println();
                    out.println("/* " + f.getEntryPoint() + " */");
                    out.print(r.getDecompiledFunction().getC());
                } else {
                    failed.add(f.getEntryPoint() + " " + f.getName() + ": " + r.getErrorMessage());
                }
            }
        }
        di.dispose();

        try (PrintWriter rep = new PrintWriter(Files.newBufferedWriter(outDir.resolve(name + ".report.txt")))) {
            rep.printf("%s: %d functions (%d unnamed), %d decompiled, %d failed; %d library prototypes applied%n",
                name, total, unnamed, ok, failed.size(), applied);
            for (String s : missing) rep.println(s);
            for (String s : failed) rep.println("FAILED " + s);
        }
        println(String.format("WizPost %s: %d functions, %d decompiled, %d failed, %d prototypes",
            name, total, ok, failed.size(), applied));
    }
}
