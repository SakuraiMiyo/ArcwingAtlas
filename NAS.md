# NAS 部署 · FlightRouting 1.1.0

适用于有 Docker Engine 和 Compose v2 的 Linux NAS。包内有已构建的网页、C++20 源码、测试、数据库脚本与离线数据。首次构建仍需要下载 Debian 基础镜像与系统编译依赖。无需在 NAS 上安装 Node、Python 或 SQL 服务。当前只交付包，未连接目标机。

## 启动

将 NAS 压缩包解压到新的独立目录，保留隐藏文件。在含 `compose.yaml` 的目录操作。先确认 8820 未占用，若冲突只调整端口映射左侧的宿主端口。不要覆盖已有同名项目。

```sh
docker compose config --quiet
docker compose build
docker compose up -d
docker compose ps
docker compose logs --tail 30 query
curl -fsS http://127.0.0.1:8820/api/health
curl -fsS 'http://127.0.0.1:8820/api/route?network=hefei&from=HFE&to=SYX&metric=time&k=1'
```

镜像构建会在容器内运行六组 CTest，再生成 SQLite。等待容器 healthy。健康检查应返回 8798 座机场、35241 条历史边和 12 条教学边，第二次请求应返回 167 分钟。也可在有 Python 的宿主执行 `python3 tests/http_checks.py`。容器使用普通用户、只读文件系统、512 MB 上限，数据在镜像内，无需挂载系统目录。更换数据后重新构建。

## 接入现有穿透

默认仅 NAS 自己能访问 `127.0.0.1:8820`。现有隧道客户端若运行在宿主机，将独立 HTTPS 子域名的源站设为此地址，转发根路径、`/assets/`、`/api/` 和 `/data/`，保留访问控制。若隧道客户端在单独容器内，请将其与 query 加入共同的专用 Docker 网络，再以 `http://query:8820` 作为容器间源站。容器自己的 127.0.0.1 指向自身。不要公开数据库服务、开发端口或主机管理面板。

本服务没有账号系统，`X-Flight-Client` 仅用于减少误触发。外部访问应在已有网关配置 TLS、认证和限流，尤其限制实时接口。数据库下载路径只含公开资料。可选的 `FLIGHT_LH_TOKEN` 由运行环境传入，令牌过期需更新。未配置仍可查询 ADS-B。不要将令牌写入仓库或截图。

用手机移动网络登录子域名，检查搜索合肥、按分钟播放、切换全球示例和实时查询。实际的公网连通性需要在部署后验收。

## 停止与回滚

```sh
docker compose down
```

保留原版本目录与对应镜像。需要回滚时在旧版目录执行 `docker compose up -d --no-build`，恢复原有代理配置并复查健康接口。不要清理其他容器、网络或卷。

若从源码仓库打包，请先构建网页，再执行 `python tools/nas-package.py`。可直接在已生成 web/dist 的仓库根目录运行 Compose。
