import SwiftUI

/// Persistent storage keys for magnetic connection config.
private enum MagneticDefaults {
    static let host = "magnetic.host"
    static let port = "magnetic.port"
    static let authToken = "magnetic.authToken"
}

@MainActor
struct MagneticConnectionSettings: View {
    @StateObject private var client = MagneticGRPCClient.shared

    @AppStorage(MagneticDefaults.host) private var host: String = "127.0.0.1"
    @AppStorage(MagneticDefaults.port) private var portStr: String = "50051"
    @AppStorage(MagneticDefaults.authToken) private var authToken: String = ""

    var body: some View {
        Section {
            VStack(alignment: .leading, spacing: 4) {
                Text("magnetic AI Service")
                    .font(.title3)
                    .fontWeight(.semibold)
                Text("Local gRPC inference server connection")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
            .padding(.vertical, 2)
        }

        Section("Connection") {
            LabeledContent("Status") {
                HStack(spacing: 6) {
                    Circle()
                        .fill(statusColor)
                        .frame(width: 8, height: 8)
                    Text(statusText)
                        .foregroundStyle(.secondary)
                }
            }

            LabeledContent("Host") {
                TextField("127.0.0.1", text: $host)
                    .textFieldStyle(.roundedBorder)
                    .frame(maxWidth: 200)
                    .disabled(client.connectionState == .connected || client.connectionState == .connecting)
            }

            LabeledContent("Port") {
                TextField("50051", text: $portStr)
                    .textFieldStyle(.roundedBorder)
                    .frame(maxWidth: 80)
                    .disabled(client.connectionState == .connected || client.connectionState == .connecting)
            }

            LabeledContent("Auth Token") {
                SecureField("optional", text: $authToken)
                    .textFieldStyle(.roundedBorder)
                    .frame(maxWidth: 200)
                    .disabled(client.connectionState == .connected || client.connectionState == .connecting)
            }

            HStack {
                Spacer()
                switch client.connectionState {
                case .disconnected, .error:
                    Button("Connect") {
                        Task { await connectToMagnetic() }
                    }
                    .buttonStyle(.borderedProminent)

                case .connecting:
                    ProgressView()
                        .scaleEffect(0.8)
                    Text("Connecting…")
                        .foregroundStyle(.secondary)

                case .connected:
                    Button("Disconnect", role: .destructive) {
                        client.disconnect()
                    }
                    .buttonStyle(.bordered)
                }
                Spacer()
            }
            .padding(.top, 4)
        }
    }

    // MARK: - Helpers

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

    private var statusText: String {
        switch client.connectionState {
        case .connected:
            return "Connected"
        case .connecting:
            return "Connecting…"
        case .disconnected:
            return "Disconnected"
        case .error(let message):
            return "Error: \(message)"
        }
    }

    private func connectToMagnetic() async {
        let port = Int(portStr) ?? 50051
        await client.connect(host: host, port: port, authToken: authToken)
    }
}
