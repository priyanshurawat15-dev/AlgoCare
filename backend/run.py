#!/usr/bin/env python
import sys
from app import create_app
from app.database.db import init_db, get_standalone_db


def _run_seed(force: bool = False):
    from app.database.seed import seed_database
    init_db()
    if not force:
        conn = get_standalone_db()
        try:
            row = conn.execute('SELECT COUNT(*) AS cnt FROM users').fetchone()
            if row and row['cnt'] > 0:
                print('Database already contains data; skipping seed to preserve existing records. Use --seed --force to reset.')
                return
        finally:
            conn.close()
    seed_database()


if __name__ == '__main__':
    if '--seed' in sys.argv:
        _run_seed(force='--force' in sys.argv)
    app = create_app()
    app.run(host='0.0.0.0', port=app.config.get('PORT', 5000), debug=app.config.get('DEBUG', False))
