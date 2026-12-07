INSTALL SONAME 'vector_centroid';
CREATE DATABASE talk_centroid;
USE talk_centroid;
CREATE TABLE points (embedding VECTOR(3));
INSERT INTO points VALUES
  (VEC_FromText('[1,2,3]')), (VEC_FromText('[3,4,5]')), (NULL);

SELECT VEC_ToText(VECTOR_CENTROID(embedding)) AS centroid
FROM points;
SELECT VEC_ToText(VECTOR_CENTROID(embedding)) AS empty_centroid
FROM points WHERE 0;

CREATE TABLE centroids AS
SELECT VECTOR_CENTROID(embedding) AS embedding FROM points;
SHOW CREATE TABLE centroids;
SELECT VEC_ToText(embedding) AS stored_centroid FROM centroids;
DROP DATABASE talk_centroid;
UNINSTALL SONAME 'vector_centroid';
