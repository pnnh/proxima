import SwiftUI

@MainActor
struct PSModelTestPage: View {
    @StateObject private var worker = WorkerService.shared
    @State private var models: [URL] = []
    @State private var selectedModel: URL? = nil
    @State private var prompt = ""
    @State private var result = ""
    @State private var isGenerating = false
    @State private var isLoadingModel = false
    @State private var modelLoadError: String? = nil

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            if models.isEmpty {
                HStack(spacing: 6) {
                    Image(systemName: "exclamationmark.triangle")
                        .foregroundStyle(.yellow)
                    Text("No .gguf models found. Searched: working dir/models, ~/.cache/models, ~/.local/models, ~/Library/Application Support/Kepler/models/")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
                .padding(10)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(.yellow.opacity(0.12), in: RoundedRectangle(cornerRadius: 6))
                .padding([.horizontal, .top])
            }

            if let err = modelLoadError {
                HStack(spacing: 6) {
                    Image(systemName: "xmark.circle")
                        .foregroundStyle(.red)
                    Text(err)
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
                .padding(10)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(.red.opacity(0.08), in: RoundedRectangle(cornerRadius: 6))
                .padding([.horizontal, .top])
            }

            Form {
                Section("Model") {
                    HStack {
                        Picker("Model", selection: $selectedModel) {
                            Text("None").tag(Optional<URL>(nil))
                            ForEach(models, id: \.self) { url in
                                Text(url.lastPathComponent).tag(Optional(url))
                            }
                        }
                        .disabled(models.isEmpty || isLoadingModel)

                        if isLoadingModel {
                            ProgressView()
                                .scaleEffect(0.7)
                                .padding(.leading, 4)
                        } else if selectedModel != nil && !isLoadingModel && modelLoadError == nil {
                            Image(systemName: "checkmark.circle.fill")
                                .foregroundStyle(.green)
                        }
                    }
                }

                Section("Prompt") {
                    TextEditor(text: $prompt)
                        .frame(minHeight: 80)
                        .font(.body)

                    Button(action: { Task { await runGenerate() } }) {
                        HStack {
                            Spacer()
                            if isGenerating {
                                ProgressView()
                                    .scaleEffect(0.8)
                                    .padding(.trailing, 4)
                                Text("Generating…")
                            } else {
                                Image(systemName: "paperplane.fill")
                                Text("Send")
                            }
                            Spacer()
                        }
                    }
                    .buttonStyle(.borderedProminent)
                    .disabled(
                        selectedModel == nil ||
                        isLoadingModel ||
                        prompt.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty ||
                        isGenerating
                    )
                    .keyboardShortcut(.defaultAction)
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
        .onAppear {
            models = ModelDiscoveryService.availableModels()
            selectedModel = models.first
        }
        .onChange(of: selectedModel) { _, newModel in
            guard let url = newModel else { return }
            Task { await loadModel(url) }
        }
    }

    private func loadModel(_ url: URL) async {
        isLoadingModel = true
        modelLoadError = nil
        result = ""
        do {
            try await WorkerService.shared.loadModel(url)
        } catch {
            modelLoadError = "Failed to load \(url.lastPathComponent): \(error.localizedDescription)"
        }
        isLoadingModel = false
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
