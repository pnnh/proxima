using Grpc.Core;
using Grpc.Net.Client;
using System;
using System.Diagnostics;
using System.Net.Http;
using System.Threading;
using System.Threading.Tasks;
using Vulcan;

namespace CsWinRTApp.Services
{
    public sealed class VulcanGrpcClient
    {
        // ── Singleton ─────────────────────────────────────────────────────────
        public static VulcanGrpcClient Shared { get; } = new VulcanGrpcClient();

        private GrpcChannel? _channel;
        private VulcanService.VulcanServiceClient? _client;
        private readonly Lock _stateLock = new();
        private string _connectionError = string.Empty;

        private ConnectionState _connectionState = ConnectionState.Disconnected;
        public ConnectionState ConnectionState
        {
            get { lock (_stateLock) return _connectionState; }
            private set
            {
                lock (_stateLock) _connectionState = value;
                ConnectionStateChanged?.Invoke(this, value);
            }
        }

        public event EventHandler<ConnectionState>? ConnectionStateChanged;

        public string LastError => _connectionError;

        public bool IsConnected => ConnectionState == ConnectionState.Connected;

        private VulcanGrpcClient() { }

        // ── Connect / Disconnect ──────────────────────────────────────────────

        public async Task ConnectAsync(string host = "127.0.0.1", int port = 50052)
        {
            ConnectionState current;
            lock (_stateLock) current = _connectionState;

            if (current != ConnectionState.Disconnected &&
                current != ConnectionState.Error)
                return;

            ConnectionState = ConnectionState.Connecting;

            try
            {
                var handler = new SocketsHttpHandler
                {
                    EnableMultipleHttp2Connections = true,
                };
                var options = new GrpcChannelOptions
                {
                    HttpHandler = handler,
                    Credentials = ChannelCredentials.Insecure,
                };

                var address = $"http://{host}:{port}";
                _channel = GrpcChannel.ForAddress(address, options);
                _client = new VulcanService.VulcanServiceClient(_channel);

                _connectionError = string.Empty;
                ConnectionState = ConnectionState.Connected;
                Debug.WriteLine($"[VulcanGrpcClient] Connected to {address}");
            }
            catch (Exception ex)
            {
                _connectionError = ex.Message;
                _channel?.Dispose();
                _channel = null;
                _client = null;
                ConnectionState = ConnectionState.Error;
                Debug.WriteLine($"[VulcanGrpcClient] Connect failed: {ex.Message}");
            }
        }

        public void Disconnect()
        {
            _client = null;
            _channel?.ShutdownAsync().GetAwaiter().GetResult();
            _channel?.Dispose();
            _channel = null;
            ConnectionState = ConnectionState.Disconnected;
            Debug.WriteLine("[VulcanGrpcClient] Disconnected.");
        }

        // ── EnsureConnectedAsync ──────────────────────────────────────────────

        private async Task EnsureConnectedAsync()
        {
            ConnectionState state;
            lock (_stateLock) state = _connectionState;

            if (state == ConnectionState.Connected) return;

            // If another task is mid-connect, wait up to 2 s for it to settle.
            if (state == ConnectionState.Connecting)
            {
                for (int i = 0; i < 20; i++)
                {
                    await Task.Delay(100).ConfigureAwait(false);
                    lock (_stateLock) state = _connectionState;
                    if (state == ConnectionState.Connected) return;
                    if (state != ConnectionState.Connecting) break;
                }
            }

            if (state != ConnectionState.Connected)
                await ConnectAsync().ConfigureAwait(false);

            lock (_stateLock) state = _connectionState;
            if (state != ConnectionState.Connected)
                throw new InvalidOperationException(
                    $"[VulcanGrpcClient] Not connected to Vulcan server: {_connectionError}");
        }

        // ── ConvertWebP ───────────────────────────────────────────────────────

        public async Task<bool> ConvertWebPAsync(
            string sourcePath,
            string destPath,
            CancellationToken ct = default)
        {
            await EnsureConnectedAsync().ConfigureAwait(false);

            VulcanService.VulcanServiceClient client;
            lock (_stateLock) client = _client!;

            try
            {
                var req  = new ConvertRequest { SourcePath = sourcePath, DestPath = destPath };
                var resp = await client.ConvertWebPAsync(req, cancellationToken: ct)
                    .ConfigureAwait(false);
                if (!resp.Success)
                    Debug.WriteLine($"[VulcanGrpcClient] ConvertWebP failed: {resp.Message}");
                return resp.Success;
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[VulcanGrpcClient] ConvertWebP error: {ex.Message}");
                return false;
            }
        }

        // ── ConvertSvg ────────────────────────────────────────────────────────

        public async Task<bool> ConvertSvgAsync(
            string sourcePath,
            string destPath,
            CancellationToken ct = default)
        {
            await EnsureConnectedAsync().ConfigureAwait(false);

            VulcanService.VulcanServiceClient client;
            lock (_stateLock) client = _client!;

            try
            {
                var req  = new ConvertRequest { SourcePath = sourcePath, DestPath = destPath };
                var resp = await client.ConvertSvgAsync(req, cancellationToken: ct)
                    .ConfigureAwait(false);
                if (!resp.Success)
                    Debug.WriteLine($"[VulcanGrpcClient] ConvertSvg failed: {resp.Message}");
                return resp.Success;
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[VulcanGrpcClient] ConvertSvg error: {ex.Message}");
                return false;
            }
        }
    }
}
