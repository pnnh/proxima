// grpc-gateway HTTP reverse proxy for the magnetic gRPC service.
// Routes HTTP/JSON requests to the local magnetic gRPC server.
//
// Usage:
//
//	MAGNETIC_GRPC_ADDR=127.0.0.1:50051 \
//	GATEWAY_HTTP_PORT=8080 \
//	AUTH_TOKEN=secret \
//	./gateway
package main

import (
	"context"
	"fmt"
	"log"
	"net/http"
	"os"
	"strings"
	"time"

	"github.com/grpc-ecosystem/grpc-gateway/v2/runtime"
	protocol "github.com/pnnh/proxima/magnetic/gateway/proto"
	"google.golang.org/grpc"
	"google.golang.org/grpc/credentials/insecure"
	"google.golang.org/grpc/metadata"
)

func getEnv(key, fallback string) string {
	if value := os.Getenv(key); value != "" {
		return value
	}
	return fallback
}

func requestToken(r *http.Request) string {
	authorization := strings.TrimSpace(r.Header.Get("Authorization"))
	if authorization != "" {
		if bearer := strings.TrimPrefix(authorization, "Bearer "); bearer != authorization {
			return strings.TrimSpace(bearer)
		}
		return authorization
	}

	return strings.TrimSpace(r.URL.Query().Get("auth_token"))
}

func authTokenMiddleware(token string, next http.Handler) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		clientToken := requestToken(r)
		if clientToken != "" && clientToken != token {
			http.Error(w, "unauthorized", http.StatusUnauthorized)
			return
		}
		next.ServeHTTP(w, r)
	})
}

func injectAuthMetadata(token string) runtime.ServeMuxOption {
	return runtime.WithMetadata(func(ctx context.Context, req *http.Request) metadata.MD {
		if token == "" {
			return nil
		}
		return metadata.Pairs("x-auth-token", token)
	})
}

func run() error {
	grpcAddr := getEnv("MAGNETIC_GRPC_ADDR", "127.0.0.1:50051")
	httpPort := getEnv("GATEWAY_HTTP_PORT", "8080")
	authToken := getEnv("AUTH_TOKEN", "")

	ctx := context.Background()
	mux := runtime.NewServeMux(injectAuthMetadata(authToken))

	if err := protocol.RegisterMagneticServiceHandlerFromEndpoint(ctx, mux, grpcAddr, []grpc.DialOption{
		grpc.WithTransportCredentials(insecure.NewCredentials()),
	}); err != nil {
		return fmt.Errorf("register magnetic gateway for %s: %w", grpcAddr, err)
	}

	if err := mux.HandlePath("GET", "/healthz", func(w http.ResponseWriter, r *http.Request, _ map[string]string) {
		w.Header().Set("Content-Type", "application/json")
		_, _ = w.Write([]byte(`{"status":"ok","backend":"` + grpcAddr + `"}`))
	}); err != nil {
		return fmt.Errorf("register healthz route: %w", err)
	}

	handler := http.Handler(mux)
	if authToken != "" {
		handler = authTokenMiddleware(authToken, handler)
	}

	srv := &http.Server{
		Addr:         ":" + httpPort,
		Handler:      handler,
		ReadTimeout:  30 * time.Second,
		WriteTimeout: 120 * time.Second,
		IdleTimeout:  60 * time.Second,
	}

	log.Printf("magnetic gateway listening on :%s -> gRPC %s", httpPort, grpcAddr)
	return srv.ListenAndServe()
}

func main() {
	if err := run(); err != nil {
		log.Fatalf("gateway: %v", err)
	}
}
