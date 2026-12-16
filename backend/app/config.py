import os
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent.parent
ROOT_DIR = BASE_DIR.parent

_IS_PROD = os.environ.get('ALGOCARE_ENV', 'development').lower() == 'production'


def _get_secret(env_name: str, dev_default: str) -> str:
    val = os.environ.get(env_name, '').strip()
    if val:
        return val
    if _IS_PROD:
        raise RuntimeError(
            f"Missing required production environment variable: {env_name}. "
            f"Set {env_name} before starting AlgoCare in production mode."
        )
    return dev_default


class Config:
    SECRET_KEY = _get_secret('SECRET_KEY', 'algocare_dev_only_secret_change_in_prod')
    JWT_SECRET = _get_secret('JWT_SECRET', 'algocare_dev_only_jwt_change_in_prod')
    JWT_EXPIRATION_HOURS = int(os.environ.get('JWT_EXPIRATION_HOURS', '24'))

    # SQLite Database File in root workspace directory
    DB_PATH = os.environ.get('DB_PATH', str(ROOT_DIR / 'mediflow.sqlite'))

    # Frontend build distribution directory for SPA serving
    FRONTEND_DIST = str(ROOT_DIR / 'frontend' / 'dist')

    PORT = int(os.environ.get('PORT', 5000))
    DEBUG = os.environ.get('FLASK_DEBUG', 'false').lower() in ('true', '1', 't')
