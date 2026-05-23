using Grpc.Core;
using Grpc.Net.Client;
using Magnetic;
using Microsoft.UI.Dispatching;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Net.Http;
using System.Runtime.CompilerServices;
using System.Threading;
using System.Threading.Tasks;

namespace CsWinRTApp.Services
{
    // -------------------------------------------------------------------------
    // ConnectionState — mirrors Kepler's Swift ConnectionState enum
    // -------------------------------------------------------------------------
    public enum ConnectionState
    {
        Disconnected,
        Connecting,
        Connected,
        Error
    }

    // -------------------------------------------------------------------------
    // MagneticGrpcClient
    // Singleton gRPC client for the magnetic inference server.
    // Equivalent to Kepler/Services/MagneticGRPCClient.swift
    // -------------------------------------------------------------------------
    public sealed class MagneticGrpcClient
    {
        // ── Singleton ─────────────────────────────────────────────────────────
        private static readonly Lazy<MagneticGrpcClient> s_instance =
            new(() => new MagneticGrpcClient());
        public static MagneticGrpcClient Shared => s_instance.Value;

        // ── State ─────────────────────────────────────────────────────────────
        private GrpcChannel? _channel;
        private MagneticService.MagneticServiceClient? _client;
        private readonly Lock _stateLock = new();
        private string _connectionError = string.Empty;

        private ConnectionState _connectionState = ConnectionState.Disconnected;
        public ConnectionState ConnectionState
        {
            get
            {
                lock (_stateLock) return _connectionState;
            }
            private set
            {
                lock (_stateLock) _connectionState = value;
                ConnectionStateChanged?.Invoke(this, value);
            }
        }

        // ── Events ────────────────────────────────────────────────────────────
        /// <summary>Raised on the UI thread whenever ConnectionState changes.</summary>
        public event EventHandler<ConnectionState>? ConnectionStateChanged;

        private MagneticGrpcClient() { }

        // ── Connect / Disconnect ──────────────────────────────────────────────

        /// <summary>
        /// Opens a gRPC channel to the magnetic server.
        /// Safe to call from any thread; transitions through Connecting → Connected/Error.
        /// </summary>
        public async Task ConnectAsync(
            string host = "127.0.0.1",
            int port = 50051,
            string authToken = "")
        {
            ConnectionState current;
            lock (_stateLock) current = _connectionState;

            if (current != ConnectionState.Disconnected &&
                current != ConnectionState.Error)
                return;

            ConnectionState = ConnectionState.Connecting;

            try
            {
                // Grpc.Net.Client requires HTTP/2; disable TLS for local server.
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

                var callOptions = string.IsNullOrEmpty(authToken)
                    ? new CallOptions()
                    : new CallOptions(new Metadata { { "x-auth-token", authToken } });

                _client = new MagneticService.MagneticServiceClient(_channel);

                // Health-check the server.
                var ping = await _client.GetStatusAsync(
                    new StatusRequest(),
                    callOptions.WithDeadline(DateTime.UtcNow.AddSeconds(5)))
                    .ConfigureAwait(false);

                _connectionError = string.Empty;
                ConnectionState = ConnectionState.Connected;
                Debug.WriteLine($"[MagneticGrpcClient] Connected to {address}, server ready={ping.Ready}");
            }
            catch (Exception ex)
            {
                _connectionError = ex.Message;
                _channel?.Dispose();
                _channel = null;
                _client = null;
                ConnectionState = ConnectionState.Error;
                Debug.WriteLine($"[MagneticGrpcClient] Connect failed: {ex.Message}");
            }
        }

        /// <summary>
        /// Returns the last connection error message (empty when connected).
        /// </summary>
        public string LastError => _connectionError;

        /// <summary>
        /// Gracefully shuts down the gRPC channel.
        /// </summary>
        public void Disconnect()
        {
            _client = null;
            _channel?.ShutdownAsync().GetAwaiter().GetResult();
            _channel?.Dispose();
            _channel = null;
            ConnectionState = ConnectionState.Disconnected;
            Debug.WriteLine("[MagneticGrpcClient] Disconnected.");
        }

        // ── Generate (server-side streaming) ─────────────────────────────────

        /// <summary>
        /// Sends a prompt and streams back generated tokens.
        /// Equivalent to Kepler's generate() returning AsyncThrowingStream&lt;String&gt;.
        /// </summary>
        public async IAsyncEnumerable<string> GenerateAsync(
            string prompt,
            int maxTokens = 512,
            string modelName = "",
            [EnumeratorCancellation] CancellationToken cancellationToken = default)
        {
            MagneticService.MagneticServiceClient client;
            lock (_stateLock)
            {
                if (_connectionState != ConnectionState.Connected || _client is null)
                    throw new InvalidOperationException("Not connected to magnetic server.");
                client = _client;
            }

            var request = new GenerateRequest
            {
                Prompt = prompt,
                MaxTokens = maxTokens,
                ModelName = modelName,
            };

            using var call = client.Generate(request,
                cancellationToken: cancellationToken);

            await foreach (var chunk in call.ResponseStream
                .ReadAllAsync(cancellationToken)
                .ConfigureAwait(false))
            {
                if (!chunk.IsFinal)
                    yield return chunk.Token;
            }
        }

        // ── ListModels (unary) ────────────────────────────────────────────────

        /// <summary>
        /// Returns the list of models known to the server.
        /// </summary>
        public async Task<System.Collections.Generic.IReadOnlyList<ModelInfo>> ListModelsAsync(
            CancellationToken cancellationToken = default)
        {
            MagneticService.MagneticServiceClient client;
            lock (_stateLock)
            {
                if (_connectionState != ConnectionState.Connected || _client is null)
                    throw new InvalidOperationException("Not connected to magnetic server.");
                client = _client;
            }

            var response = await client.ListModelsAsync(
                new ListModelsRequest(),
                cancellationToken: cancellationToken)
                .ConfigureAwait(false);

            return response.Models;
        }

        // ── LoadModel (unary) ─────────────────────────────────────────────────

        /// <summary>
        /// Instructs the server to load the model at <paramref name="modelPath"/>.
        /// </summary>
        public async Task<LoadModelResponse> LoadModelAsync(
            string modelPath,
            CancellationToken cancellationToken = default)
        {
            MagneticService.MagneticServiceClient client;
            lock (_stateLock)
            {
                if (_connectionState != ConnectionState.Connected || _client is null)
                    throw new InvalidOperationException("Not connected to magnetic server.");
                client = _client;
            }

            return await client.LoadModelAsync(
                new LoadModelRequest { ModelPath = modelPath },
                cancellationToken: cancellationToken)
                .ConfigureAwait(false);
        }

        // ── GetStatus (unary) ─────────────────────────────────────────────────

        /// <summary>
        /// Returns true if the server is ready (model loaded).
        /// </summary>
        public async Task<bool> GetStatusAsync(
            CancellationToken cancellationToken = default)
        {
            MagneticService.MagneticServiceClient client;
            lock (_stateLock)
            {
                if (_connectionState != ConnectionState.Connected || _client is null)
                    throw new InvalidOperationException("Not connected to magnetic server.");
                client = _client;
            }

            var response = await client.GetStatusAsync(
                new StatusRequest(),
                cancellationToken: cancellationToken)
                .ConfigureAwait(false);

            return response.Ready;
        }
    }
}
