import AppKit
import SwiftUI

@MainActor
struct PSModelTestPage: View {
    @StateObject private var client = MagneticGRPCClient.shared
    @EnvironmentObject var router: Router

    @State private var prompt: String = ""
    @State private var streamingResult: String = ""
    @State private var generateTask: Task<Void, Never>? = nil
    @State private var showError: Bool = false
    @State private var errorMessage: String = ""

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            Form {
                Section("Prompt") {
                    TextEditor(text: $prompt)
                        .frame(minHeight: 80)
                        .font(.body)

                    HStack {
                        Button(action: startGenerate) {
                            HStack {
                                Spacer()
                                if generateTask != nil {
                                    ProgressView().scaleEffect(0.8).padding(.trailing, 4)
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
                            client.connectionState != .connected ||
                            prompt.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty ||
                            generateTask != nil
                        )
                        .keyboardShortcut(.defaultAction)

                        if generateTask != nil {
                            Button("Stop") { cancelGenerate() }
                                .buttonStyle(.bordered)
                        }
                    }
                }

                Section("Result") {
                    if generateTask != nil && streamingResult.isEmpty {
                        HStack(spacing: 8) {
                            ProgressView()
                            Text("Waiting for tokens…")
                                .foregroundStyle(.secondary)
                        }
                    } else if !streamingResult.isEmpty {
                        ScrollView {
                            Text(streamingResult)
                                .textSelection(.enabled)
                                .frame(maxWidth: .infinity, alignment: .leading)
                                .padding(4)
                        }
                        .frame(minHeight: 120, maxHeight: 400)
                    } else {
                        Text("Output will appear here.")
                            .foregroundStyle(.tertiary)
                    }
                }
            }
            .formStyle(.grouped)
        }
        .navigationTitle("Model Test")
        .toolbarBackground(Color(NSColor.controlBackgroundColor), for: .windowToolbar)
        .toolbarBackground(.visible, for: .windowToolbar)
        .toolbar {
            ToolbarItem(placement: .navigation) {
                Button(action: { router.navigateBack() }) {
                    Image(systemName: "chevron.left")
                }
                .help("返回")
            }

            ToolbarItem(placement: .primaryAction) {
                switch client.connectionState {
                case .disconnected, .error:
                    Button("连接") {
                        Task { await client.connect() }
                    }
                    .buttonStyle(.borderedProminent)
                case .connecting:
                    HStack(spacing: 6) {
                        ProgressView().controlSize(.small)
                        Text("连接中…").foregroundStyle(.secondary)
                    }
                    .disabled(true)
                case .connected:
                    Button("断开") { client.disconnect() }
                        .buttonStyle(.bordered)
                }
            }
        }
        .alert("Error", isPresented: $showError) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(errorMessage)
        }
    }

    // MARK: - Actions

    private func startGenerate() {
        guard generateTask == nil else { return }
        streamingResult = ""
        let promptText = prompt
        generateTask = Task {
            do {
                for try await token in client.generate(prompt: promptText) {
                    streamingResult += token
                }
            } catch {
                if !Task.isCancelled {
                    errorMessage = error.localizedDescription
                    showError = true
                }
            }
            generateTask = nil
        }
    }

    private func cancelGenerate() {
        generateTask?.cancel()
        generateTask = nil
    }
}
