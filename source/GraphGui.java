/*
 * GraphGui.java
 * Java Swing GUI for Lab 11 Graph Applications.
 * Java is used only for GUI and calls the C program GraphEngine for graph operations.
 *
 * Compile on Windows:
 *     javac GraphGui.java
 * Run on Windows:
 *     java GraphGui
 * Make sure GraphEngine.exe is in the same folder.
 */
import javax.swing.*;
import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.List;

public class GraphGui extends JFrame {
    static class Edge {
        int u, v, w;
        Edge(int u, int v, int w) { this.u = u; this.v = v; this.w = w; }
        String key() { return Math.min(u, v) + "-" + Math.max(u, v); }
        public String toString() { return "v" + u + " - v" + v + " : cost " + w; }
    }

    private final JTextField vertexField = new JTextField("6", 4);
    private final JTextField edgeField = new JTextField("9", 4);
    private final JTextField sourceField = new JTextField("0", 4);
    private final JTextField targetField = new JTextField("5", 4);
    private final JTextArea outputArea = new JTextArea(9, 60);
    private final GraphPanel graphPanel = new GraphPanel();

    private int vertices = 0;
    private final List<Edge> edges = new ArrayList<>();
    private final Set<String> highlightedMst = new HashSet<>();
    private final Set<String> highlightedPath = new HashSet<>();
    private final Set<Integer> articulationVertices = new HashSet<>();

    public GraphGui() {
        super("Lab 11 Graph Applications");
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setLayout(new BorderLayout(8, 8));

        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT));
        JButton generateButton = new JButton("Generate");
        JButton mstButton = new JButton("MST");
        JButton shortestButton = new JButton("Shortest Path");
        JButton articulationButton = new JButton("Articulation");
        JButton verifyButton = new JButton("Verify");

        top.add(new JLabel("Vertices:")); top.add(vertexField);
        top.add(new JLabel("Edges:")); top.add(edgeField);
        top.add(generateButton);
        top.add(mstButton);
        top.add(new JLabel("Source:")); top.add(sourceField);
        top.add(new JLabel("Target:")); top.add(targetField);
        top.add(shortestButton);
        top.add(articulationButton);
        top.add(verifyButton);

        outputArea.setEditable(false);
        outputArea.setFont(new Font(Font.MONOSPACED, Font.PLAIN, 12));
        JScrollPane outputScrollPane = new JScrollPane(outputArea);
        outputScrollPane.setMinimumSize(new Dimension(100, 80));
        graphPanel.setMinimumSize(new Dimension(300, 250));

        JSplitPane splitPane = new JSplitPane(JSplitPane.VERTICAL_SPLIT, graphPanel, outputScrollPane);
        splitPane.setResizeWeight(0.75);
        splitPane.setOneTouchExpandable(true);
        splitPane.setContinuousLayout(true);

        add(top, BorderLayout.NORTH);
        add(splitPane, BorderLayout.CENTER);

        generateButton.addActionListener(e -> generateGraph());
        mstButton.addActionListener(e -> showMst());
        shortestButton.addActionListener(e -> showShortestPath());
        articulationButton.addActionListener(e -> showArticulation());
        verifyButton.addActionListener(e -> verify());

        setSize(950, 720);
        setLocationRelativeTo(null);
    }

    private String engineName() {
        String os = System.getProperty("os.name").toLowerCase();
        return os.contains("win") ? "GraphEngine.exe" : "./GraphEngine";
    }

    private List<String> runEngine(String... args) throws Exception {
        List<String> command = new ArrayList<>();
        command.add(engineName());
        command.addAll(Arrays.asList(args));
        ProcessBuilder pb = new ProcessBuilder(command);
        pb.directory(new File("."));
        pb.redirectErrorStream(true);
        Process process = pb.start();
        List<String> lines = new ArrayList<>();
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(process.getInputStream()))) {
            String line;
            while ((line = reader.readLine()) != null) lines.add(line);
        }
        int exit = process.waitFor();
        if (exit != 0) throw new RuntimeException(String.join("\n", lines));
        return lines;
    }

    private Path writeGraphToTempFile() throws IOException {
        Path file = Files.createTempFile("lab11_graph_", ".txt");
        try (PrintWriter pw = new PrintWriter(Files.newBufferedWriter(file))) {
            pw.println(vertices + " " + edges.size());
            for (Edge e : edges) pw.println(e.u + " " + e.v + " " + e.w);
        }
        return file;
    }

    private void clearHighlights() {
        highlightedMst.clear();
        highlightedPath.clear();
        articulationVertices.clear();
    }

    private void generateGraph() {
        try {
            int v = Integer.parseInt(vertexField.getText().trim());
            int e = Integer.parseInt(edgeField.getText().trim());
            List<String> lines = runEngine("generate", String.valueOf(v), String.valueOf(e));
            parseGraph(lines);
            clearHighlights();
            outputArea.setText("Generated graph:\n" + graphSummary());
            graphPanel.repaint();
        } catch (Exception ex) {
            showError(ex);
        }
    }

    private void parseGraph(List<String> lines) {
        edges.clear();
        for (String line : lines) {
            String[] p = line.trim().split("\\s+");
            if (p.length == 3 && p[0].equals("GRAPH")) {
                vertices = Integer.parseInt(p[1]);
            } else if (p.length == 4 && p[0].equals("EDGE")) {
                edges.add(new Edge(Integer.parseInt(p[1]), Integer.parseInt(p[2]), Integer.parseInt(p[3])));
            }
        }
    }

    private String graphSummary() {
        StringBuilder sb = new StringBuilder();
        sb.append("Vertices: ").append(vertices).append("\n");
        sb.append("Edges: ").append(edges.size()).append("\n");
        for (Edge e : edges) sb.append(e).append("\n");
        return sb.toString();
    }

    private void showMst() {
        if (edges.isEmpty()) { outputArea.setText("Please generate a graph first."); return; }
        try {
            Path file = writeGraphToTempFile();
            List<String> lines = runEngine("mst", file.toString());
            clearHighlights();
            StringBuilder sb = new StringBuilder("Minimum Cost Spanning Tree:\n");
            for (String line : lines) {
                sb.append(line).append("\n");
                String[] p = line.trim().split("\\s+");
                if (p.length == 4 && p[0].equals("MST_EDGE")) {
                    int u = Integer.parseInt(p[1]);
                    int v = Integer.parseInt(p[2]);
                    highlightedMst.add(Math.min(u, v) + "-" + Math.max(u, v));
                }
            }
            outputArea.setText(sb.toString());
            graphPanel.repaint();
        } catch (Exception ex) { showError(ex); }
    }

    private void showShortestPath() {
        if (edges.isEmpty()) { outputArea.setText("Please generate a graph first."); return; }
        try {
            int src = Integer.parseInt(sourceField.getText().trim());
            int dst = Integer.parseInt(targetField.getText().trim());
            Path file = writeGraphToTempFile();
            List<String> lines = runEngine("shortest", file.toString(), String.valueOf(src), String.valueOf(dst));
            clearHighlights();
            StringBuilder sb = new StringBuilder("Shortest Path:\n");
            for (String line : lines) {
                sb.append(line).append("\n");
                String[] p = line.trim().split("\\s+");
                if (p.length == 4 && p[0].equals("PATH_EDGE")) {
                    int u = Integer.parseInt(p[1]);
                    int v = Integer.parseInt(p[2]);
                    highlightedPath.add(Math.min(u, v) + "-" + Math.max(u, v));
                }
            }
            outputArea.setText(sb.toString());
            graphPanel.repaint();
        } catch (Exception ex) { showError(ex); }
    }

    private void showArticulation() {
        if (edges.isEmpty()) { outputArea.setText("Please generate a graph first."); return; }
        try {
            Path file = writeGraphToTempFile();
            List<String> lines = runEngine("articulation", file.toString());
            clearHighlights();
            StringBuilder sb = new StringBuilder("Articulation Point Result:\n");
            for (String line : lines) {
                sb.append(line).append("\n");
                if (line.startsWith("ARTICULATION_POINTS")) {
                    String[] p = line.trim().split("\\s+");
                    for (int i = 1; i < p.length; i++) {
                        if (!p[i].equals("none")) articulationVertices.add(Integer.parseInt(p[i]));
                    }
                }
            }
            outputArea.setText(sb.toString());
            graphPanel.repaint();
        } catch (Exception ex) { showError(ex); }
    }

    private void verify() {
        if (edges.isEmpty()) { outputArea.setText("Please generate a graph first."); return; }
        try {
            int src = Integer.parseInt(sourceField.getText().trim());
            int dst = Integer.parseInt(targetField.getText().trim());
            Path file = writeGraphToTempFile();
            List<String> lines = runEngine("verify", file.toString(), String.valueOf(src), String.valueOf(dst));
            outputArea.setText("Verification Result:\n" + String.join("\n", lines));
        } catch (Exception ex) { showError(ex); }
    }

    private void showError(Exception ex) {
        outputArea.setText("Error:\n" + ex.getMessage());
    }

    class GraphPanel extends JPanel {
        GraphPanel() { setBackground(Color.WHITE); }

        protected void paintComponent(Graphics g) {
            super.paintComponent(g);
            Graphics2D g2 = (Graphics2D) g;
            g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            if (vertices == 0) {
                g2.drawString("Click Generate to create a graph.", 30, 30);
                return;
            }

            int w = getWidth();
            int h = getHeight();
            int cx = w / 2, cy = h / 2;
            int radius = Math.max(120, Math.min(w, h) / 2 - 70);
            Point[] points = new Point[vertices];
            for (int i = 0; i < vertices; i++) {
                double angle = 2 * Math.PI * i / vertices - Math.PI / 2;
                points[i] = new Point(cx + (int)(radius * Math.cos(angle)), cy + (int)(radius * Math.sin(angle)));
            }

            for (Edge e : edges) {
                String key = e.key();
                if (highlightedMst.contains(key)) g2.setColor(new Color(210, 35, 35));
                else if (highlightedPath.contains(key)) g2.setColor(new Color(40, 90, 220));
                else g2.setColor(Color.GRAY);
                g2.setStroke(new BasicStroke(highlightedMst.contains(key) || highlightedPath.contains(key) ? 3f : 1.2f));
                Point a = points[e.u], b = points[e.v];
                g2.drawLine(a.x, a.y, b.x, b.y);
                int mx = (a.x + b.x) / 2;
                int my = (a.y + b.y) / 2;
                g2.setColor(Color.BLACK);
                g2.drawString(String.valueOf(e.w), mx, my);
            }

            for (int i = 0; i < vertices; i++) {
                Point p = points[i];
                if (articulationVertices.contains(i)) g2.setColor(new Color(255, 160, 35));
                else g2.setColor(new Color(90, 160, 255));
                g2.fillOval(p.x - 18, p.y - 18, 36, 36);
                g2.setColor(Color.BLACK);
                g2.drawOval(p.x - 18, p.y - 18, 36, 36);
                g2.drawString("v" + i, p.x - 8, p.y + 5);
            }
        }
    }

    public static void main(String[] args) {
        SwingUtilities.invokeLater(() -> new GraphGui().setVisible(true));
    }
}
