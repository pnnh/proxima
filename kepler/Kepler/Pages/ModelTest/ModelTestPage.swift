import SwiftUI

@MainActor
struct PSModelTestPage: View {
    @StateObject private var client = MagneticGRPCClient.shared

    @State private var prompt: String = ""
    @State private var streamingResult: String = ""
    @State private var generateTask: Task<Void, Never>? = nil
    @State private var showError: Bool = false
    @State private var errorMessage: String = ""

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            connectionStatusBar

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
        .alert("Error", isPresented: $showError) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(errorMessage)
        }
    }

    // MARK: - Connection status bar

    private var connectionStatusBar: some View {
        HStack(spacing: 8) {
            Circle()
                .fill(statusColor)
                .frame(width: 8, height: 8)
            Text(statusLabel)
                .font(.caption)
                .foregroundStyle(.secondary)
            Spacer()
            if client.connectionState == .disconnected {
                Button("Connect") {
                    Task { await client.connect() }
                }
                .font(.caption)
                .buttonStyle(.borderless)
            } else if client.connectionState == .connected {
                Button("Disconnect") { client.disconnect() }
                    .font(.caption)
                    .buttonStyle(.borderless)
            }
        }
        .padding(.horizontal, 16)
        .padding(.vertical, 8)
        .background(.bar)
    }

    private var statusColor: Color {
        switch client.connectionState {
        case .connected:
            return .green
        case .connecting:
            return .yellow
        case .disconnected:
            return .gray
        case .error:
            return .red
        }
    }

    private var statusLabel: String {
        switch client.connectionState {
        case .connected:
            return "Connected to magnetic"
        case .connecting:
            return "Connecting…"
        case .disconnected:
            return "Disconnected"
        case .error(let msg):
            return "Error: \(msg)"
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
