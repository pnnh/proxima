import SwiftUI

@MainActor
struct PSModelTestPage: View {
    @State private var models: [URL] = []
    @State private var selectedModel: URL? = nil
    @State private var prompt = ""
    @State private var result = ""
    @State private var isGenerating = false

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            if models.isEmpty {
                HStack(spacing: 6) {
                    Image(systemName: "exclamationmark.triangle")
                        .foregroundStyle(.yellow)
                    Text("No .gguf models found. Place models in ~/Library/Application Support/Kepler/models/")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
                .padding(10)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(.yellow.opacity(0.12), in: RoundedRectangle(cornerRadius: 6))
                .padding([.horizontal, .top])
            }

            Form {
                Section("Model") {
                    Picker("Model", selection: $selectedModel) {
                        Text("None").tag(Optional<URL>(nil))
                        ForEach(models, id: \.self) { url in
                            Text(url.lastPathComponent).tag(Optional(url))
                        }
                    }
                    .disabled(models.isEmpty)
                }

                Section("Prompt") {
                    TextEditor(text: $prompt)
                        .frame(minHeight: 80)
                        .font(.body)
                }

                Section("Result") {
                    if isGenerating {
                        HStack(spacing: 8) {
                            ProgressView()
                            Text("Generating…")
                                .foregroundStyle(.secondary)
                        }
                    } else if !result.isEmpty {
                        Text(result)
                            .textSelection(.enabled)
                            .frame(maxWidth: .infinity, alignment: .leading)
                    } else {
                        Text("Output will appear here.")
                            .foregroundStyle(.tertiary)
                    }
                }
            }
            .formStyle(.grouped)
        }
        .navigationTitle("Model Test")
        .toolbar {
            ToolbarItem(placement: .primaryAction) {
                Button("Send") {
                    Task { await runGenerate() }
                }
                .keyboardShortcut(.defaultAction)
                .disabled(
                    models.isEmpty ||
                    prompt.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty ||
                    isGenerating
                )
            }
        }
        .onAppear {
            models = ModelDiscoveryService.availableModels()
            selectedModel = models.first
        }
    }

    private func runGenerate() async {
        isGenerating = true
        result = ""
        do {
            result = try await WorkerService.shared.generate(prompt)
        } catch {
            result = "Error: \(error.localizedDescription)"
        }
        isGenerating = false
    }
}
