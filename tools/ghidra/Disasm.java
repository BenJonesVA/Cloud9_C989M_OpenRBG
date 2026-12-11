// Headless: disassemble functions containing given addresses (args: outfile addr...)
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import java.io.*;
public class Disasm extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs(); PrintWriter pw = new PrintWriter(new FileWriter(a[0]));
    for (int i = 1; i < a.length; i++) {
      Function f = getFunctionContaining(toAddr(a[i]));
      pw.println("\n===== " + f.getEntryPoint() + " " + f.getName());
      for (Instruction ins : currentProgram.getListing().getInstructions(f.getBody(), true))
        pw.println(ins.getAddress() + "  " + ins);
    }
    pw.close();
  }
}
