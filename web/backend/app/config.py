from pydantic_settings import BaseSettings, SettingsConfigDict


class Settings(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", env_file_encoding="utf-8", extra="ignore")

    database_url: str = "mysql+pymysql://root:password@127.0.0.1:3306/basketball_score"
    serial_port: str = "COM3"
    serial_baud: int = 115200
    serial_log_verbose: bool = False
    serial_mock: bool = False
    cors_origins: str = "http://localhost:5173"

    dashscope_api_key: str = ""
    qwen_model: str = "qwen-turbo"
    qwen_commentary_enabled: bool = True
    qwen_max_tokens: int = 150
    game_time_seconds: int = 2400

    @property
    def cors_origin_list(self) -> list[str]:
        return [o.strip() for o in self.cors_origins.split(",") if o.strip()]


settings = Settings()
