-- RED Database 3. Run once as owner on the original project schema.
-- Existing USERS logins. Use one physical connection per login.
-- No server accounts created. SYSDBA is not restricted by application views.
SET AUTODDL OFF;
CREATE EXCEPTION EX_CONF_DENIED 'No active profile or invalid check owner';
CREATE OR ALTER VIEW V_CONF_PROFILE AS
 SELECT id_user, full_name, role FROM users
 WHERE is_active=1 AND role IN ('admin','analyst')
 AND id_user=CAST(RDB$GET_CONTEXT('USER_SESSION','CONF_UID') AS INTEGER);
CREATE VIEW V_CONF_HISTORY AS
 SELECT c.id_check, c.check_date, c.fragments_count, c.verdict, d.title, u.full_name
 FROM checks c LEFT JOIN documents d ON d.id_document=c.document_id
 LEFT JOIN users u ON u.id_user=c.user_id
 WHERE EXISTS (SELECT 1 FROM V_CONF_PROFILE p WHERE p.role='admin' OR p.id_user=c.user_id);
CREATE VIEW V_CONF_ACCOUNTS AS
 SELECT id_user,username,full_name,role FROM users
 WHERE EXISTS (SELECT 1 FROM V_CONF_PROFILE WHERE role='admin');
CREATE VIEW V_CONF_AUDIT AS
 SELECT id_log,user_id,action_type,action_date,details FROM audit_log
 WHERE EXISTS (SELECT 1 FROM V_CONF_PROFILE WHERE role='admin');
CREATE VIEW V_CONF_TEMPLATES AS
 SELECT id_template,name,content FROM templates
 WHERE EXISTS (SELECT 1 FROM V_CONF_PROFILE);
SET TERM ^ ;
CREATE OR ALTER PROCEDURE CONF_LOGIN(p_login VARCHAR(50), p_password VARCHAR(255)) AS
 DECLARE VARIABLE uid INTEGER;
 DECLARE VARIABLE app_role VARCHAR(20);
 DECLARE VARIABLE changed INTEGER;
BEGIN
 changed=RDB$SET_CONTEXT('USER_SESSION','CONF_UID',NULL);
 SELECT id_user, role FROM users
 WHERE username=:p_login AND password_hash=:p_password AND is_active=1
 AND role IN ('admin','analyst') INTO :uid,:app_role;
 IF (uid IS NOT NULL) THEN
 BEGIN
   INSERT INTO audit_log(user_id,action_type,action_date,details)
   VALUES (:uid,'USER_LOGIN',CURRENT_TIMESTAMP,:app_role);
   changed=RDB$SET_CONTEXT('USER_SESSION','CONF_UID',CAST(:uid AS VARCHAR(12)));
 END
END^
CREATE PROCEDURE CONF_SAVE(p_title VARCHAR(200),p_text BLOB SUB_TYPE TEXT,p_source VARCHAR(20))
 RETURNS (new_check_id INTEGER) AS
 DECLARE VARIABLE uid INTEGER;
 DECLARE VARIABLE doc INTEGER;
BEGIN
 SELECT id_user FROM V_CONF_PROFILE INTO :uid;
 IF (uid IS NULL) THEN EXCEPTION EX_CONF_DENIED;
 INSERT INTO documents(title,content,source,author_id)
 VALUES (:p_title,:p_text,:p_source,:uid) RETURNING id_document INTO :doc;
 SELECT new_check_id FROM SP_REGISTER_CHECK(:doc,:uid,1.0,'found') INTO :new_check_id;
 SUSPEND;
END^
CREATE PROCEDURE CONF_FRAGMENT(p_check INTEGER,p_type VARCHAR(30),p_value VARCHAR(100),
 p_position INTEGER,p_length INTEGER,p_template INTEGER) AS
BEGIN
 IF (NOT EXISTS (SELECT 1 FROM checks c JOIN V_CONF_PROFILE p ON p.id_user=c.user_id
   WHERE c.id_check=:p_check)) THEN EXCEPTION EX_CONF_DENIED;
 INSERT INTO detected_fragments(check_id,fragment_type,frag_value,frag_position,frag_length,matched_template_id)
 VALUES (:p_check,:p_type,:p_value,:p_position,:p_length,:p_template);
END^
SET TERM ; ^
GRANT SELECT ON users TO VIEW V_CONF_PROFILE;
GRANT SELECT ON users TO VIEW V_CONF_HISTORY;
GRANT SELECT ON documents TO VIEW V_CONF_HISTORY;
GRANT SELECT ON checks TO VIEW V_CONF_HISTORY;
GRANT SELECT ON users TO VIEW V_CONF_ACCOUNTS;
GRANT SELECT ON templates TO VIEW V_CONF_TEMPLATES;
GRANT SELECT ON audit_log TO VIEW V_CONF_AUDIT;
GRANT SELECT ON V_CONF_PROFILE TO VIEW V_CONF_HISTORY;
GRANT SELECT ON V_CONF_PROFILE TO VIEW V_CONF_ACCOUNTS;
GRANT SELECT ON V_CONF_PROFILE TO VIEW V_CONF_AUDIT;
GRANT SELECT ON V_CONF_PROFILE TO VIEW V_CONF_TEMPLATES;
GRANT SELECT ON users TO PROCEDURE CONF_LOGIN;
GRANT INSERT ON audit_log TO PROCEDURE CONF_LOGIN;
GRANT SELECT ON V_CONF_PROFILE TO PROCEDURE CONF_SAVE;
GRANT INSERT,SELECT ON documents TO PROCEDURE CONF_SAVE;
GRANT EXECUTE ON PROCEDURE SP_REGISTER_CHECK TO PROCEDURE CONF_SAVE;
GRANT INSERT,SELECT ON checks TO PROCEDURE SP_REGISTER_CHECK;
GRANT INSERT ON audit_log TO TRIGGER TRG_CHECKS_AUDIT;
GRANT SELECT ON V_CONF_PROFILE TO PROCEDURE CONF_FRAGMENT;
GRANT SELECT ON checks TO PROCEDURE CONF_FRAGMENT;
GRANT INSERT ON detected_fragments TO PROCEDURE CONF_FRAGMENT;
GRANT SELECT,UPDATE ON checks TO TRIGGER TRG_FRAGMENTS_COUNT;
COMMIT;
