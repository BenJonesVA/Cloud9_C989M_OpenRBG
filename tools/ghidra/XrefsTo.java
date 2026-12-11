// Headless: list references to given addresses (args: outfile addr...)
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
public class XrefsTo extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs(); PrintWriter pw = new PrintWriter(new FileWriter(a[0]));
    for (int i = 1; i < a.length; i++) {
      pw.println("== " + a[i]);
      for (Reference r : getReferencesTo(toAddr(a[i]))) {
        Function f = getFunctionContaining(r.getFromAddress());
        pw.println("  " + r.getFromAddress() + " " + r.getReferenceType() + " " + (f == null ? "?" : f.getName()));
      }
    }
    pw.close();
  }
}
