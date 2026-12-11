// Headless: decompile functions at given addresses (args: outfile addr...)
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;
public class Decomp extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs(); PrintWriter pw = new PrintWriter(new FileWriter(a[0]));
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    for (int i = 1; i < a.length; i++) {
      Function f = getFunctionContaining(toAddr(a[i]));
      if (f == null) { pw.println("// no function at " + a[i]); continue; }
      DecompileResults r = d.decompileFunction(f, 180, monitor);
      pw.println("\n// ===== " + f.getEntryPoint() + " " + f.getName());
      pw.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// failed " + r.getErrorMessage());
    }
    pw.close();
  }
}
